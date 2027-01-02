#include "Audio.h"
#include "Camera.h"
#include "Hotbar.h"
#include "Inventory.h"
#include "ItemDragger.h"
#include "ItemStack.h"
#include "Player.h"
#include "World.h"
#include "core/TextureArray.h"
#include "renderer/BlockOutlineRenderer.h"
#include "renderer/HotbarRenderer.h"
#include "renderer/HUDRenderer.h"
#include "renderer/InventoryRenderer.h"
#include "renderer/SkyRenderer.h"
#include "renderer/TextRenderer.h"
#include "renderer/WorldRenderer.h"

#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <imgui.h>
#include <imgui_impl_glfw.h>
#include <imgui_impl_opengl3.h>

#include <fstream>
#include <iostream>
#include <memory>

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
std::unique_ptr<ItemDragger> itemDragger;
std::unique_ptr<SkyRenderer> skyRenderer;
std::unique_ptr<TextRenderer> textRenderer;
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
                itemDragger->OnMousePress((float)g_mouseX, (float)g_mouseY, g_width, g_height, inventory, hotbar);
            else if (action == GLFW_RELEASE)
                itemDragger->OnMouseRelease((float)g_mouseX, (float)g_mouseY, g_width, g_height, inventory, hotbar);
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
    glfwWindowHint(GLFW_SCALE_TO_MONITOR, GLFW_FALSE);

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
    
	TextureSpecification atlasSpec = { .flipVertically = false, .magFilter = TextureMagFilter::Nearest, .minFilter = TextureMinFilter::LinearMipmapLinear, .maxMipLevel = 5 };
	blockAtlasTextureArray = std::make_unique<TextureArray>("assets/textures/atlas.png", 16, 16, atlasSpec);
    
    textRenderer = std::make_unique<TextRenderer>();
    itemDragger = std::make_unique<ItemDragger>();
	blockOutlineRenderer = std::make_unique<BlockOutlineRenderer>();
	hotbarRenderer = std::make_unique<HotbarRenderer>(*blockAtlasTextureArray, *textRenderer);
    hudRenderer = std::make_unique<HUDRenderer>();
	inventoryRenderer = std::make_unique<InventoryRenderer>(*blockAtlasTextureArray, *textRenderer);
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
    if (!Audio::StartWindLoop())
        std::cerr << "Failed to load wind ambience from assets/sounds/wind\n";
    ALuint placeSound = Audio::LoadOgg("assets/sounds/place.ogg");

    inventory.Load();
    hotbar.Load();

    hotbar.slots[0].type = COBBLESTONE, hotbar.slots[0].count = 100;
    hotbar.slots[1].type = GLASS, hotbar.slots[1].count = 100;
    hotbar.slots[2].type = SNOW, hotbar.slots[2].count = 100;
    hotbar.slots[3].type = OAK_PLANKS, hotbar.slots[3].count = 100;
    hotbar.slots[4].type = OAK_LOG, hotbar.slots[4].count = 100;
    hotbar.slots[5].type = COBBLESTONE, hotbar.slots[5].count = 100;
    hotbar.slots[6].type = POOP, hotbar.slots[6].count = 100;
    hotbar.slots[7].type = BASALT, hotbar.slots[7].count = 100;
    hotbar.slots[8].type = TALL_GRASS, hotbar.slots[8].count = 100;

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
            player.isFalling = false;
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
                    for (int i = 0; i < Hotbar::size; i++)
                    {
                        if (hotbar.slots[i].type == broken && hotbar.slots[i].count < ItemStack::maxCount)
                        {
                            hotbar.slots[i].count++;
                            placed = true;
                            break;
                        }
                    }

                    // Потом существующий стак в инвентаре
                    if (!placed)
                    {
                        for (int i = 0; i < Inventory::size; i++)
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
                        for (int i = 0; i < Hotbar::size; i++)
                        {
                            if (hotbar.slots[i].type == AIR)
                            {
                                hotbar.slots[i].type = broken;
                                hotbar.slots[i].count = 1;
                                placed = true;
                                break;
                            }
                        }
                    }

                    // Потом свободный слот в инвентаре
                    if (!placed)
                    {
                        for (int i = 0; i < Inventory::size; i++)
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

                    if (hotbar.slots[hotbar.activeSlot].count > 0)
                    {
                    Audio::Play3D(placeSound, placeX + 0.5f, placeY + 0.5f, placeZ + 0.5f);
                    }
                    world.RebuildChunkAt(placeX, placeY, placeZ);

                    // Трата блока 
                    hotbar.slots[hotbar.activeSlot].count--;
                    if (hotbar.slots[hotbar.activeSlot].count <= 0)
                        hotbar.slots[hotbar.activeSlot].type = AIR;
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

        // Цикл дня/ночи
        g_timeOfDay += deltaTime * 0.0005f; // 1000 секунд = одни сутки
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

        hudRenderer->Render(g_width, g_height, static_cast<int>(player.health), deltaTime);

		// Hotbar and inventory rendering
        glDisable(GL_CULL_FACE);

        hotbarRenderer->Render(g_width, g_height, hotbar);
        inventoryRenderer->Render(g_width, g_height, (float)g_mouseX, (float)g_mouseY, inventory, *itemDragger);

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
    textRenderer.reset();
    worldRenderer.reset();

	blockAtlasTextureArray.reset();

    glfwTerminate();
    return 0;
}