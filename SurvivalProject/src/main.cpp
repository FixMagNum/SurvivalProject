#include "Audio.h"
#include "Camera.h"
#include "Hotbar.h"
#include "Inventory.h"
#include "Player.h"
#include "World.h"
#include "core/TextureArray.h"
#include "renderer/BlockOutlineRenderer.h"
#include "renderer/HotbarRenderer.h"
#include "renderer/HUDRenderer.h"
#include "renderer/InventoryRenderer.h"
#include "renderer/SkyRenderer.h"
#include "renderer/WorldRenderer.h"
#include "utils/ScreenCoords.h"

#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <imgui.h>
#include <imgui_impl_glfw.h>
#include <imgui_impl_opengl3.h>

#include <fstream>

// Глобальные переменные
Camera camera(glm::vec3(0.0f, 120.0f, 3.0f));
Player player(glm::vec3(0.0f, 120.0f, 0.0f));
Hotbar hotbar;
Inventory inventory;

std::unique_ptr<TextureArray> blockAtlasTextureArray;
std::unique_ptr<BlockOutlineRenderer> blockOutlineRenderer;
std::unique_ptr<HotbarRenderer> hotbarRenderer;
std::unique_ptr<HUDRenderer> hudRenderer;
std::unique_ptr<InventoryRenderer> inventoryRenderer;
std::unique_ptr<SkyRenderer> skyRenderer;
std::unique_ptr<WorldRenderer> worldRenderer;

static double g_scrollDelta = 0.0;
static float g_timeOfDay = 0.45f; // 0.0 = рассвет, 0.5 = закат, 1.0 = рассвет

static float g_width = 800.0f;
static float g_height = 600.0f;

static bool g_fullscreen = false;
static bool g_wireframe = false;
static int  g_windowedX = 100, g_windowedY = 100;
static int  g_windowedW = 800, g_windowedH = 600;

// Флаги кликов мыши (устанавливаются в callback, читаются в game loop)
static bool g_leftClick = false;
static bool g_rightClick = false;
static bool g_prevSpace = false;
static bool g_prevF = false;

static double g_mouseX = 0.0, g_mouseY = 0.0;

static void scroll_callback(GLFWwindow* /*window*/, double /*xoffset*/, double yoffset)
{
    g_scrollDelta += yoffset;
}

static void framebuffer_size_callback(GLFWwindow* /*window*/, int width, int height)
{
    if (width == 0 || height == 0) return; // минимизация окна
    g_width = (float)width;
    g_height = (float)height;
    glViewport(0, 0, width, height);

    camera.SetAspectRatio((float)g_width / (float)g_height);
}

static void mouse_callback(GLFWwindow* /*window*/, double xpos, double ypos)
{
    g_mouseX = xpos;
    g_mouseY = ypos;

    static float lastX = 400, lastY = 300;
    static bool  firstMouse = true;

    if (firstMouse) { lastX = (float)xpos; lastY = (float)ypos; firstMouse = false; }

    if (inventory.isOpen)
    {
        // Обновляем lastX/lastY чтобы не было рывка при закрытии
        lastX = (float)xpos;
        lastY = (float)ypos;
        return;
    }

    float xoffset = (float)xpos - lastX;
    float yoffset = lastY - (float)ypos;
    lastX = (float)xpos;
    lastY = (float)ypos;

    camera.ProcessMouse(xoffset, yoffset);
}

static void mouse_button_callback(GLFWwindow* /*window*/, int button, int action, int /*mods*/)
{
    if (inventory.isOpen)
    {
        if (button == GLFW_MOUSE_BUTTON_LEFT)
        {
            if (action == GLFW_PRESS)
                inventory.OnMousePress((float)g_mouseX, (float)g_mouseY, g_width, g_height, hotbar);
            else if (action == GLFW_RELEASE)
                inventory.OnMouseRelease((float)g_mouseX, (float)g_mouseY, g_width, g_height, hotbar);
        }
        return; // не передаём клики в мир когда инвентарь открыт
    }

    if (action == GLFW_PRESS)
    {
        if (button == GLFW_MOUSE_BUTTON_LEFT)  g_leftClick = true;
        if (button == GLFW_MOUSE_BUTTON_RIGHT) g_rightClick = true;
    }
}

static void key_callback(GLFWwindow* window, int key, int /*scancode*/, int action, int /*mods*/)
{
    if (key == GLFW_KEY_F3 && action == GLFW_PRESS)
    {
        g_wireframe = !g_wireframe;
    }

    if (key == GLFW_KEY_F11 && action == GLFW_PRESS)
    {
        g_fullscreen = !g_fullscreen;

        if (g_fullscreen)
        {
            // Запоминаем текущее положение и размер окна
            glfwGetWindowPos(window, &g_windowedX, &g_windowedY);
            glfwGetWindowSize(window, &g_windowedW, &g_windowedH);

            // Переходим в fullscreen на текущем мониторе
            GLFWmonitor* monitor = glfwGetPrimaryMonitor();
            const GLFWvidmode* mode = glfwGetVideoMode(monitor);
            glfwSetWindowMonitor(window, monitor, 0, 0,
                mode->width, mode->height, mode->refreshRate);
        }
        else
        {
            // Возвращаемся в оконный режим
            glfwSetWindowMonitor(window, nullptr,
                g_windowedX, g_windowedY,
                g_windowedW, g_windowedH, 0);
        }
    }

    if (key == GLFW_KEY_E && action == GLFW_PRESS)
    {
        inventory.isOpen = !inventory.isOpen;
        glfwSetInputMode(window, GLFW_CURSOR,
            inventory.isOpen ? GLFW_CURSOR_NORMAL : GLFW_CURSOR_DISABLED);
    }
}

static void SavePlayerPos(glm::vec3 pos)
{
    std::filesystem::create_directories("saves");
    std::ofstream f("saves/player.bin", std::ios::binary);
    if (!f) return;
    f.write((char*)&pos.x, sizeof(float));
    f.write((char*)&pos.y, sizeof(float));
    f.write((char*)&pos.z, sizeof(float));
}

static bool LoadPlayerPos(glm::vec3& pos)
{
    std::ifstream f("saves/player.bin", std::ios::binary);
    if (!f) return false;
    f.read((char*)&pos.x, sizeof(float));
    f.read((char*)&pos.y, sizeof(float));
    f.read((char*)&pos.z, sizeof(float));
    return true;
}

int main()
{
    glfwInit();
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    //glfwWindowHint(GLFW_SAMPLES, 4);

    GLFWwindow* window = glfwCreateWindow((int)g_width, (int)g_height, "SurvivalProject", NULL, NULL);
    glfwMakeContextCurrent(window);

    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);
    glfwSetKeyCallback(window, key_callback);
    glfwSetCursorPosCallback(window, mouse_callback);
    glfwSetMouseButtonCallback(window, mouse_button_callback);
    glfwSetScrollCallback(window, scroll_callback);
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);

    // Получаем реальный размер фреймбуфера сразу после создания окна
    // (на Retina/HiDPI он может отличаться от размера окна)
    int fbW, fbH;
    glfwGetFramebufferSize(window, &fbW, &fbH);
    g_width = (float)fbW;
    g_height = (float)fbH;

    gladLoadGLLoader((GLADloadproc)glfwGetProcAddress);
    glViewport(0, 0, fbW, fbH);

    camera.SetAspectRatio(g_width / g_height);
    
	TextureSpecification atlasSpec = { .magFilter = TextureMagFilter::Nearest, .minFilter = TextureMinFilter::LinearMipmapLinear, .maxMipLevel = 5 };
	blockAtlasTextureArray = std::make_unique<TextureArray>("assets/textures/atlas.png", 16, 16, atlasSpec);

	blockOutlineRenderer = std::make_unique<BlockOutlineRenderer>();
	hotbarRenderer = std::make_unique<HotbarRenderer>(*blockAtlasTextureArray);
    hudRenderer = std::make_unique<HUDRenderer>();
	inventoryRenderer = std::make_unique<InventoryRenderer>(*blockAtlasTextureArray);
    skyRenderer = std::make_unique<SkyRenderer>();
	worldRenderer = std::make_unique<WorldRenderer>(*blockAtlasTextureArray);

    // Dear ImGui
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.IniFilename = nullptr; // не создаём imgui.ini

    ImGui::StyleColorsDark();
    ImGui_ImplGlfw_InitForOpenGL(window, true);
    ImGui_ImplOpenGL3_Init("#version 330");

    // OpenGL состояние
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_CULL_FACE);
    glCullFace(GL_BACK);
    glFrontFace(GL_CCW);
    //glEnable(GL_MULTISAMPLE);
    //glfwSwapInterval(1);

    Audio::Init();
    Audio::LoadSounds();
    ALuint placeSound = Audio::LoadOgg("assets/sounds/place.ogg");

    inventory.Load();
    hotbar.Load();

    hotbar.slots[0] = COBBLESTONE, hotbar.counts[0] = 64;
    hotbar.slots[1] = GLASS, hotbar.counts[1] = 64;
    hotbar.slots[2] = SNOW, hotbar.counts[2] = 64;
    hotbar.slots[3] = OAK_PLANKS, hotbar.counts[3] = 64;
    hotbar.slots[4] = OAK_LOG, hotbar.counts[4] = 64;
    hotbar.slots[5] = COBBLESTONE, hotbar.counts[5] = 64;
    hotbar.slots[6] = POOP, hotbar.counts[6] = 64;
    hotbar.slots[7] = BASALT, hotbar.counts[7] = 64;
    hotbar.slots[8] = TALL_GRASS, hotbar.counts[8] = 64;

    // Мир
    World world;

    // Запускаем начальную генерацию спавн-области, но не блокируем кадр
    world.Update(int(player.position.x), int(player.position.y), int(player.position.z), camera.Front);

    // Находим поверхность в точке спавна
    int spawnY = 150;
    for (int y = 500; y >= 0; y--)
    {
        BlockType b = world.GetBlock(0, y, 0);
        if (b != AIR && b != WATER)
        {
            spawnY = y + 1;
            break;
        }
    }

    // Загружаем позицию игрока если есть сохранение
    glm::vec3 savedPos;
    if (LoadPlayerPos(savedPos))
    {
        player.position = savedPos;
        camera.Position = savedPos + glm::vec3(0.0f, Player::EYE_HEIGHT, 0.0f);
    }
    else
    {
        player.position = glm::vec3(0.0f, (float)spawnY, 0.0f);
        camera.Position = player.position + glm::vec3(0.0f, Player::EYE_HEIGHT, 0.0f);
    }

    // Timing / FPS
    double previousTime = 0.0, currentTime = 0.0, timeDifference = 0.0;
    unsigned int counter = 0;
    int lastVisibleChunks = 0;

    // Сглаженные значения для ImGui (чтобы не дёргались)
    float displayFPS = 0.f;
    float displayMS = 0.f;

    float deltaTime = 0.0f, lastFrame = 0.0f;

    // Текущий чанк игрока (для обнаружения смены)
    int lastPlayerCX = INT_MIN, lastPlayerCZ = INT_MIN, lastPlayerCY = INT_MIN;

    // Game loop
    while (!glfwWindowShouldClose(window))
    {
        // Timing
        currentTime = glfwGetTime();
        timeDifference = currentTime - previousTime;
        counter++;
        if (timeDifference >= 1.0 / 30.0)
        {
            displayFPS = (float)((1.0 / timeDifference) * counter);
            displayMS = (float)((timeDifference / counter) * 1000.0);
            previousTime = currentTime;
            counter = 0;
        }

        float currentFrame = (float)glfwGetTime();
        deltaTime = currentFrame - lastFrame;
        lastFrame = currentFrame;

        // Ограничиваем deltaTime — при ресайзе/фризах игрок не проваливается
        if (deltaTime > 0.05f) deltaTime = 0.05f;

        // Клавиатура
        player.moveForward = glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS;
        player.moveBack = glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS;
        player.moveLeft = glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS;
        player.moveRight = glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS;
        player.isSprinting = glfwGetKey(window, GLFW_KEY_LEFT_CONTROL) == GLFW_PRESS;
        bool wantsCrouch = glfwGetKey(window, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS;
        bool spaceDown = (glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS);
        bool fDown = (glfwGetKey(window, GLFW_KEY_F) == GLFW_PRESS);

        if (fDown && !g_prevF)
        {
            player.ToggleFlight();
        }
        g_prevF = fDown;

        if (player.isFlying)
        {
            player.isCrouching = false;

            if (spaceDown)
                player.RequestFlyUp();

            if (wantsCrouch)
                player.RequestFlyDown();

            g_prevSpace = spaceDown;
        }
        else
        {
            // Если хочет встать — проверяем есть ли место
            if (!wantsCrouch && player.isCrouching)
            {
                // Проверяем есть ли место для полного роста
                float half = Player::WIDTH / 2.0f;
                int minX = (int)floor(player.position.x - half);
                int maxX = (int)floor(player.position.x + half - 0.001f);
                int minZ = (int)floor(player.position.z - half);
                int maxZ = (int)floor(player.position.z + half - 0.001f);
                int topY = (int)floor(player.position.y + Player::HEIGHT - 0.001f);

                bool canStand = true;
                for (int x = minX; x <= maxX && canStand; x++)
                    for (int z = minZ; z <= maxZ && canStand; z++)
                        if (player.IsSolid(x, topY, z, world))
                            canStand = false;

                player.isCrouching = !canStand; // встаём только если есть место
            }
            else
            {
                player.isCrouching = wantsCrouch;
            }

            if (spaceDown && !g_prevSpace)
            {
                if (player.inWater)
                    player.RequestSwimUp();
                else
                    player.RequestJump();
            }

            g_prevSpace = spaceDown;
        }

        // Обновляем физику и двигаем камеру
        player.Update(deltaTime, world, camera);

        Audio::SetListener(
            camera.Position.x,
            camera.Position.y,
            camera.Position.z,
            camera.Front.x,
            camera.Front.y,
            camera.Front.z,
            camera.Up.x,
            camera.Up.y,
            camera.Up.z
        );

        // Респаун после смерти
        static float respawnTime = -1.0f; // время респауна
        static bool respawnPending = false;

        if (player.isDead)
        {
            player.position = glm::vec3(0.0f, 150.0f, 0.0f);
            player.velocity = glm::vec3(0.0f);
            player.health = Player::MAX_HEALTH;
            player.isDead = false;
            player.coyoteTimer = 0.0f;
            player.jumpBufferTimer = 0.0f;
            player.isGrounded = false;
            camera.Position = player.position + glm::vec3(0.0f, Player::EYE_HEIGHT, 0.0f);
            respawnTime = currentFrame;
            respawnPending = true;
            lastPlayerCX = INT_MIN;
            lastPlayerCY = INT_MIN;
            lastPlayerCZ = INT_MIN;
        }

        if (respawnPending)
        {
            // Замораживаем игрока — гравитация не действует
            player.velocity = glm::vec3(0.0f);

            bool chunkReady = false;
            {
                std::lock_guard<std::mutex> lock(world.chunkMapMutex);
                auto it = world.chunkMap.find({ 0, 7, 0 });
                chunkReady = (it != world.chunkMap.end() &&
                    it->second->state.load() == ChunkState::Uploaded);
            }

            if (chunkReady)
            {
                respawnPending = false;
                for (int y = 500; y >= 0; y--)
                {
                    BlockType b = world.GetBlock(0, y, 0);
                    if (b != AIR && b != WATER) { spawnY = y + 1; break; }
                }
                player.position = glm::vec3(0.0f, (float)spawnY, 0.0f);
                player.velocity = glm::vec3(0.0f);
                player.coyoteTimer = 0.0f;
                player.jumpBufferTimer = 0.0f;
                player.isGrounded = false;
                camera.Position = player.position + glm::vec3(0.0f, Player::EYE_HEIGHT, 0.0f);
            }
        }

        // Динамическая подгрузка
        int playerCX = (int)floor(camera.Position.x / Chunk::SIZE_X);
        int playerCY = (int)floor(camera.Position.y / Chunk::SIZE_Y);
        int playerCZ = (int)floor(camera.Position.z / Chunk::SIZE_Z);

        // Выгрузка каждый кадр
        world.UnloadDistantChunks(playerCX, playerCY, playerCZ);

        bool forceUpdate = currentFrame < 5.0f;
        bool respawnUpdate = (respawnTime >= 0.0f && currentFrame - respawnTime < 5.0f);

        if (forceUpdate || respawnUpdate || playerCX != lastPlayerCX || playerCY != lastPlayerCY || playerCZ != lastPlayerCZ)
        {
            world.Update(playerCX, playerCY, playerCZ, camera.Front);
            lastPlayerCX = playerCX;
            lastPlayerCY = playerCY;
            lastPlayerCZ = playerCZ;
        }

        // Загружаем на GPU не более 4 чанков за кадр (без фризов)
        world.UploadPendingChunks(4);

        // Raycast + клики мыши
        // Дальность взаимодействия 6 блоков (как в Minecraft)
        RaycastResult hit = world.Raycast(camera.Position, camera.Front, 6.0f);

        if (g_leftClick)
        {
            g_leftClick = false;
            if (hit.hit)
            {
                BlockType broken = world.GetBlock(hit.worldX, hit.worldY, hit.worldZ);

                // Разрушаем блок — ставим AIR
                world.SetBlock(hit.worldX, hit.worldY, hit.worldZ, AIR);
                Audio::PlayBlockBreak(broken,
                    hit.worldX + 0.5f,
                    hit.worldY + 0.5f,
                    hit.worldZ + 0.5f
                );
                world.RebuildChunkAt(hit.worldX, hit.worldY, hit.worldZ);

                // Кладём блок в инвентарь
                if (broken != AIR)
                {
                    bool placed = false;

                    // Сначала ищем существующий стак в хотбаре
                    for (int i = 0; i < Hotbar::SLOTS; i++)
                    {
                        if (hotbar.slots[i] == broken && hotbar.counts[i] < 64)
                        {
                            hotbar.counts[i]++;
                            placed = true;
                            break;
                        }
                    }

                    // Потом существующий стак в инвентаре
                    if (!placed)
                    {
                        for (int i = 0; i < Inventory::SIZE; i++)
                        {
                            if (inventory.slots[i].type == broken && inventory.slots[i].count < 64)
                            {
                                inventory.slots[i].count++;
                                placed = true;
                                break;
                            }
                        }
                    }

                    // Только если нигде нет — свободный слот в хотбаре
                    if (!placed)
                    {
                        for (int i = 0; i < Hotbar::SLOTS; i++)
                        {
                            if (hotbar.slots[i] == AIR)
                            {
                                hotbar.slots[i] = broken;
                                hotbar.counts[i] = 1;
                                placed = true;
                                break;
                            }
                        }
                    }

                    // Потом свободный слот в инвентаре
                    if (!placed)
                    {
                        for (int i = 0; i < Inventory::SIZE; i++)
                        {
                            if (inventory.slots[i].type == AIR)
                            {
                                inventory.slots[i] = { broken, 1 };
                                placed = true;
                                break;
                            }
                        }
                    }
                }
            }
        }

        if (g_rightClick)
        {
            g_rightClick = false;
            if (hit.hit)
            {
                // Ставим блок на грань (нормаль показывает куда)
                int placeX = hit.worldX + hit.normalX;
                int placeY = hit.worldY + hit.normalY;
                int placeZ = hit.worldZ + hit.normalZ;

                // Не ставим блок внутри игрока (упрощённая проверка)
                glm::vec3 playerMin = player.position - glm::vec3(Player::WIDTH / 2.0f, 0.0f, Player::WIDTH / 2.0f);
                glm::vec3 playerMax = player.position + glm::vec3(
                    Player::WIDTH / 2.0f,
                    player.isCrouching ? Player::CROUCH_HEIGHT : Player::HEIGHT,
                    Player::WIDTH / 2.0f
                );
                bool insidePlayer =
                    (placeX     < playerMax.x && placeX + 1 > playerMin.x) &&
                    (placeY     < playerMax.y && placeY + 1 > playerMin.y) &&
                    (placeZ     < playerMax.z && placeZ + 1 > playerMin.z);

                if (!insidePlayer && world.GetBlock(placeX, placeY, placeZ) == AIR)
                {
                    // Используем активный блок при ПКМ
                    world.SetBlock(placeX, placeY, placeZ, hotbar.GetActiveBlock());
                    Audio::Play3D(placeSound,
                        placeX + 0.5f,
                        placeY + 0.5f,
                        placeZ + 0.5f
                    );
                    world.RebuildChunkAt(placeX, placeY, placeZ);

                    // Трата блока 
                    hotbar.counts[hotbar.activeSlot]--;
                    if (hotbar.counts[hotbar.activeSlot] <= 0)
                        hotbar.slots[hotbar.activeSlot] = AIR;
                }
            }
        }

        // Колесо мыши
        if (g_scrollDelta != 0.0) {
            hotbar.ScrollSlot(g_scrollDelta > 0 ? -1 : 1);
            g_scrollDelta = 0.0;
        }

        // Цифровые клавиши 1-9
        for (int i = 0; i < 9; i++)
            if (glfwGetKey(window, GLFW_KEY_1 + i) == GLFW_PRESS)
                hotbar.SetSlot(i);

        // ImGui новый кадр
        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();

        // ImGui оверлей со статистикой
        ImGui::SetNextWindowPos(ImVec2(10.f, 10.f), ImGuiCond_Always);
        ImGui::SetNextWindowSize(ImVec2(0.f, 0.f), ImGuiCond_Always);
        ImGui::SetNextWindowBgAlpha(0.45f);

        ImGuiWindowFlags overlayFlags =
            ImGuiWindowFlags_NoDecoration |
            ImGuiWindowFlags_NoInputs |
            ImGuiWindowFlags_NoMove |
            ImGuiWindowFlags_NoSavedSettings |
            ImGuiWindowFlags_NoBringToFrontOnFocus;

        ImGui::Begin("##stats", nullptr, overlayFlags);
        ImGui::Text("FPS: %6.1f", displayFPS);
        ImGui::Text("Frametime: %6.2f ms", displayMS);
        ImGui::Separator();
        ImGui::Text("Visible chunks: %d", lastVisibleChunks);
        ImGui::Text("Total chunks: %d", (int)world.chunkMap.size());
        ImGui::Separator();
        ImGui::Text("Time: %.2f", g_timeOfDay);
        ImGui::Separator();
        ImGui::Text("XYZ: %.3f / %.3f / %.3f", player.position.x, player.position.y, player.position.z);
        ImGui::End();

        // Счётчики в хотбаре
        constexpr float SLOT_SIZE = 50.0f;
        constexpr float PADDING = 4.0f;
        float totalW = Hotbar::SLOTS * SLOT_SIZE + (Hotbar::SLOTS - 1) * PADDING;
        float startX = (g_width - totalW) / 2.0f;
        float startY = g_height - SLOT_SIZE - 16.0f;

        for (int i = 0; i < Hotbar::SLOTS; i++)
        {
            if (hotbar.slots[i] == AIR) continue;

            float x = startX + i * (SLOT_SIZE + PADDING);

            // Позиционируем текст в правом нижнем углу слота
            ImGui::SetNextWindowPos(ImVec2(x + SLOT_SIZE - 18.0f, startY + SLOT_SIZE - 18.0f), ImGuiCond_Always);
            ImGui::SetNextWindowSize(ImVec2(20.0f, 18.0f), ImGuiCond_Always);
            ImGui::SetNextWindowBgAlpha(0.0f);

            ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));
            ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0, 0, 0, 0));
            ImGui::PushStyleColor(ImGuiCol_Border, ImVec4(0, 0, 0, 0));

            ImGui::Begin(("##count" + std::to_string(i)).c_str(), nullptr,
                ImGuiWindowFlags_NoDecoration |
                ImGuiWindowFlags_NoInputs |
                ImGuiWindowFlags_NoMove |
                ImGuiWindowFlags_NoSavedSettings |
                ImGuiWindowFlags_NoBringToFrontOnFocus);

            ImGui::SetCursorPos(ImVec2(1, 1));                              // смещение тени
            ImGui::TextColored(ImVec4(0, 0, 0, 1), "%d", hotbar.counts[i]); // тёмный
            ImGui::SetCursorPos(ImVec2(0, 0));                              // основной текст
            ImGui::Text("%d", hotbar.counts[i]);                            // белый

            ImGui::End();
            ImGui::PopStyleVar();
            ImGui::PopStyleColor(2);
        }

        if (inventory.isOpen)
        {
            constexpr float INV_SLOT_SIZE = 50.0f;
            constexpr float INV_PADDING = 4.0f;
            float invTotalW = Inventory::COLS * INV_SLOT_SIZE + (Inventory::COLS - 1) * INV_PADDING;
            float invTotalH = Inventory::ROWS * INV_SLOT_SIZE + (Inventory::ROWS - 1) * INV_PADDING;
            float invStartX = (g_width - invTotalW) / 2.0f;
            float invStartY = (g_height - invTotalH) / 2.0f;

            for (int i = 0; i < Inventory::SIZE; i++)
            {
                if (inventory.slots[i].type == AIR) continue;
                if (inventory.dragFromInventory && i == inventory.dragSlot) continue;

                int row = i / Inventory::COLS;
                int col = i % Inventory::COLS;
                float x = invStartX + col * (INV_SLOT_SIZE + INV_PADDING);
                float y = invStartY + row * (INV_SLOT_SIZE + INV_PADDING);

                ImGui::SetNextWindowPos(ImVec2(x + INV_SLOT_SIZE - 18.0f, FlipScreenY(y, g_height) - 18.0f), ImGuiCond_Always);
                ImGui::SetNextWindowSize(ImVec2(20.0f, 18.0f), ImGuiCond_Always);
                ImGui::SetNextWindowBgAlpha(0.0f);

                ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));
                ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0, 0, 0, 0));
                ImGui::PushStyleColor(ImGuiCol_Border, ImVec4(0, 0, 0, 0));

                ImGui::Begin(("##invcount" + std::to_string(i)).c_str(), nullptr,
                    ImGuiWindowFlags_NoDecoration |
                    ImGuiWindowFlags_NoInputs |
                    ImGuiWindowFlags_NoMove |
                    ImGuiWindowFlags_NoSavedSettings |
                    ImGuiWindowFlags_NoBringToFrontOnFocus);

                ImGui::SetCursorPos(ImVec2(1, 1));
                ImGui::TextColored(ImVec4(0, 0, 0, 1), "%d", inventory.slots[i].count);
                ImGui::SetCursorPos(ImVec2(0, 0));
                ImGui::Text("%d", inventory.slots[i].count);

                ImGui::End();
                ImGui::PopStyleColor(2);
                ImGui::PopStyleVar();
            }
        }

        // Полоска здоровья
        ImGui::SetNextWindowPos(ImVec2(g_width / 2.0f - 100.0f, g_height - 90.0f), ImGuiCond_Always);
        ImGui::SetNextWindowSize(ImVec2(200.0f, 20.0f), ImGuiCond_Always);
        ImGui::SetNextWindowBgAlpha(0.0f);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));
        ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0, 0, 0, 0));
        ImGui::PushStyleColor(ImGuiCol_Border, ImVec4(0, 0, 0, 0));
        ImGui::PushStyleColor(ImGuiCol_PlotHistogram, ImVec4(0.8f, 0.1f, 0.1f, 1.0f));
        ImGui::PushStyleColor(ImGuiCol_FrameBg, ImVec4(0.0f, 0.0f, 0.0f, 0.25f));

        ImGui::Begin("##health", nullptr,
            ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoInputs |
            ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoSavedSettings |
            ImGuiWindowFlags_NoBringToFrontOnFocus);

        ImGui::ProgressBar(player.health / Player::MAX_HEALTH, ImVec2(200.0f, 15.0f));

        ImGui::End();
        ImGui::PopStyleColor(4);
        ImGui::PopStyleVar();

        if (player.health < Player::MAX_HEALTH * 0.3f)
        {
            float alpha = (1.0f - player.health / (Player::MAX_HEALTH * 0.3f)) * 0.3f;
            ImGui::SetNextWindowPos(ImVec2(0, 0));
            ImGui::SetNextWindowSize(ImVec2(g_width, g_height));
            ImGui::SetNextWindowBgAlpha(alpha);
            ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0.8f, 0.0f, 0.0f, 1.0f));
            ImGui::Begin("##damage", nullptr,
                ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoInputs |
                ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoSavedSettings |
                ImGuiWindowFlags_NoBringToFrontOnFocus);
            ImGui::End();
            ImGui::PopStyleColor();
        }

        // Цикл дня/ночи
        g_timeOfDay += deltaTime * 0.005f; // 1000 секунд = одни сутки
        if (g_timeOfDay > 1.0f) g_timeOfDay -= 1.0f;

        // Угол солнца: 0 = горизонт (рассвет), PI/2 = зенит (полдень), PI = горизонт (закат)
        float sunAngle = g_timeOfDay * glm::two_pi<float>();
        glm::vec3 sunDir = glm::normalize(glm::vec3(
            cos(sunAngle),
            sin(sunAngle),
            0.3f
        ));

        // Цвет и яркость света по времени суток
        float sunHeight = sunDir.y; // -1..1

        glm::vec3 dayTint = glm::vec3(1.00f, 0.98f, 0.92f);
        glm::vec3 sunsetTint = glm::vec3(1.00f, 0.65f, 0.35f);
        glm::vec3 nightTint = glm::vec3(0.22f, 0.26f, 0.40f);

        float dayFactor = glm::smoothstep(-0.15f, 0.25f, sunHeight);
        float horizonFactor = 1.0f - glm::clamp(std::abs(sunHeight) * 6.0f, 0.0f, 1.0f);

        glm::vec3 lightTint = glm::mix(nightTint, dayTint, dayFactor);
        lightTint = glm::mix(lightTint, sunsetTint, horizonFactor * dayFactor);

        float nightAmbientFactor = glm::mix(0.55f, 1.0f, glm::smoothstep(-0.25f, -0.15f, sunHeight));

        float ambient = glm::mix(0.16f, 1.5f, dayFactor) * nightAmbientFactor;

        BlockType cameraBlock = world.GetBlock(
            (int)floor(camera.Position.x),
            (int)floor(camera.Position.y),
            (int)floor(camera.Position.z)
        );
        bool underwater = (cameraBlock == WATER);

        // Рендер
        skyRenderer->Update(camera, g_timeOfDay, deltaTime);

        glm::vec3 clearColor = underwater ? SkyColors::UnderwaterFog : skyRenderer->GetSkyPalette().horizonColor;

        glClearColor(clearColor.r, clearColor.g, clearColor.b, 1.0f);

        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        glEnable(GL_DEPTH_TEST);
        glDepthMask(GL_FALSE);

        if (g_wireframe)
        {
            glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
            glLineWidth(3.0f);
        }

        skyRenderer->Render(camera, underwater);

        worldRenderer->Render(world, camera, skyRenderer->GetSkyPalette(), lightTint, ambient, underwater, currentFrame);

        if (g_wireframe)
        {
            glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
        }

		// Block outline rendering
        if (hit.hit && world.GetBlock(hit.worldX, hit.worldY, hit.worldZ) != WATER)
        {
            glm::vec3 blockCenter(
                hit.worldX + 0.5f,
                hit.worldY + 0.5f,
                hit.worldZ + 0.5f
            );

            blockOutlineRenderer->Render(blockCenter, camera);
        }

        // HUD rendering
        glDisable(GL_DEPTH_TEST);

        hudRenderer->Render(g_width, g_height);

		// Hotbar and inventory rendering
        glDisable(GL_CULL_FACE);

        hotbarRenderer->Render(g_width, g_height, hotbar);
        inventoryRenderer->Render(g_width, g_height, (float)g_mouseX, (float)g_mouseY, inventory);
        
        glEnable(GL_CULL_FACE);
        glEnable(GL_DEPTH_TEST);

        // ImGui rendering
        ImGui::Render();
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

	// ImGui shutdown
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();

    SavePlayerPos(player.position);

    inventory.Save();
    hotbar.Save();
    Audio::Shutdown();

    blockOutlineRenderer.reset();
    hotbarRenderer.reset();
    hudRenderer.reset();
    inventoryRenderer.reset();
    skyRenderer.reset();
    worldRenderer.reset();

	blockAtlasTextureArray.reset();

    glfwTerminate();
    return 0;
}