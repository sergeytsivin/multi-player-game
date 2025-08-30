#include "GameEngine.h"
#include <SFML/Graphics.hpp>
#include <iostream>
#include <string>
#include <memory>
#include <ctime>
#include <cstdlib>

// Window dimensions
const int WINDOW_WIDTH = 1280;
const int WINDOW_HEIGHT = 720;

// Default network port
const int DEFAULT_PORT = 12345;

int main(int argc, char* argv[]) {
    // Seed random number generator
    std::srand(static_cast<unsigned int>(std::time(nullptr)));
    
    // Parse command line arguments
    std::string playerName = "Player";
    int port = DEFAULT_PORT;
    
    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        
        if (arg == "--name" && i + 1 < argc) {
            playerName = argv[i + 1];
            ++i;
        }
        else if (arg == "--port" && i + 1 < argc) {
            port = std::atoi(argv[i + 1]);
            ++i;
        }
        else if (arg == "--help") {
            std::cout << "Usage: " << argv[0] << " [options]" << std::endl;
            std::cout << "Options:" << std::endl;
            std::cout << "  --name <name>    Set player name (default: Player)" << std::endl;
            std::cout << "  --port <port>    Set network port (default: 12345)" << std::endl;
            std::cout << "  --help           Show this help message" << std::endl;
            return 0;
        }
    }
    
    // Create game engine
    game::GameEngine gameEngine;
    
    if (!gameEngine.Initialize(playerName, port)) {
        std::cerr << "Failed to initialize game engine" << std::endl;
        return 1;
    }
    
    if (!gameEngine.Start()) {
        std::cerr << "Failed to start game engine" << std::endl;
        return 1;
    }
    
    // Create SFML window
    sf::RenderWindow window(sf::VideoMode({WINDOW_WIDTH, WINDOW_HEIGHT}), "Space Adventure");
    window.setFramerateLimit(60);
    
    // Load spaceship texture
    sf::Texture spaceshipTexture;
    if (!spaceshipTexture.loadFromFile("assets/spaceship.png")) {
        // Create a simple triangle shape as fallback
        std::cout << "Failed to load spaceship texture, using fallback shape" << std::endl;
    }
    
    // Load projectile texture
    sf::Texture projectileTexture;
    if (!projectileTexture.loadFromFile("assets/projectile.png")) {
        // Create a simple circle shape as fallback
        std::cout << "Failed to load projectile texture, using fallback shape" << std::endl;
    }
    
    // Create font for text rendering
    sf::Font font;
    if (!font.openFromFile("assets/font.ttf")) {
        // Use default font as fallback
        std::cout << "Failed to load font, using fallback font" << std::endl;
    }
    
    // Create text for displaying player info
    sf::Text playerInfoText{font, "Hello", 14};
    // playerInfoText.setFont(font);
    // playerInfoText.setCharacterSize(14);
    playerInfoText.setFillColor(sf::Color::White);
    // playerInfoText.setPosition(10, 10);
    
    // Set rendering callbacks
    gameEngine.SetRenderSpaceshipCallback([&](const game::Spaceship& spaceship) {
        // Create spaceship sprite or shape
        sf::CircleShape shape(spaceship.GetRadius());
        
        if (spaceshipTexture.getSize().x > 0) {
            // Use texture
            sf::Sprite sprite(spaceshipTexture);
            sprite.setOrigin({spaceshipTexture.getSize().x / 2.0f, spaceshipTexture.getSize().y / 2.0f});
            sprite.setPosition({spaceship.GetPosition().x, spaceship.GetPosition().y});
            sprite.setRotation(sf::degrees(spaceship.GetRotation()));
            
            // Set color based on health
            float healthPercent = spaceship.GetHealth() / 100.0f;
            sf::Color color(255, static_cast<std::uint8_t>(255 * healthPercent), static_cast<std::uint8_t>(255 * healthPercent));
            sprite.setColor(color);
            
            // Draw sprite
            window.draw(sprite);
        } else {
            // Use fallback shape
            shape.setOrigin({spaceship.GetRadius(), spaceship.GetRadius()});
            shape.setPosition({spaceship.GetPosition().x, spaceship.GetPosition().y});
            shape.setRotation(sf::degrees(spaceship.GetRotation() * 180.0f / 3.14159f));
            
            // Set color based on health and player type
            float healthPercent = spaceship.GetHealth() / 100.0f;
            sf::Color color;
            
            if (spaceship.GetPlayerName() == playerName) {
                // Local player: green
                color = sf::Color(0, static_cast<std::uint8_t>(255 * healthPercent), 0);
            } else {
                // Remote player: red
                color = sf::Color(static_cast<std::uint8_t>(255 * healthPercent), 0, 0);
            }
            
            shape.setFillColor(color);
            
            // Draw shape
            window.draw(shape);
        }
        
        // Draw player name
        sf::Text nameText(font, spaceship.GetPlayerName(), 12);
        nameText.setFillColor(sf::Color::White);
        auto bounds = nameText.getLocalBounds();
        nameText.setOrigin({bounds.size.x / 2.0f, bounds.size.y / 2.0f});
        nameText.setPosition({spaceship.GetPosition().x, spaceship.GetPosition().y - spaceship.GetRadius() - 20.0f});
        window.draw(nameText);
    });
    
    gameEngine.SetRenderProjectileCallback([&](const game::Projectile& projectile) {
        // Create projectile sprite or shape
        sf::CircleShape shape(projectile.GetRadius());
        
        if (projectileTexture.getSize().x > 0) {
            // Use texture
            sf::Sprite sprite(projectileTexture);
            sprite.setOrigin({projectileTexture.getSize().x / 2.0f, projectileTexture.getSize().y / 2.0f});
            sprite.setPosition({projectile.GetPosition().x, projectile.GetPosition().y});
            
            // Set color based on owner
            if (projectile.GetOwnerName() == playerName) {
                // Local player: green
                sprite.setColor(sf::Color::Green);
            } else {
                // Remote player: red
                sprite.setColor(sf::Color::Red);
            }
            
            // Draw sprite
            window.draw(sprite);
        } else {
            // Use fallback shape
            shape.setOrigin({projectile.GetRadius(), projectile.GetRadius()});
            shape.setPosition({projectile.GetPosition().x, projectile.GetPosition().y});
            
            // Set color based on owner
            if (projectile.GetOwnerName() == playerName) {
                // Local player: green
                shape.setFillColor(sf::Color::Green);
            } else {
                // Remote player: red
                shape.setFillColor(sf::Color::Red);
            }
            
            // Draw shape
            window.draw(shape);
        }
    });
    
    // Game loop
    sf::Clock clock;
    
    while (window.isOpen()) {
        // Calculate delta time
        float deltaTime = clock.restart().asSeconds();
        
        // Process events
        while (auto event = window.pollEvent()) {
            if (event->is<sf::Event::Closed>()) {
                window.close();
            }
        }
        
        // Handle input
        bool thrustForward = sf::Keyboard::isKeyPressed(sf::Keyboard::Key::W) || sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Up);
        bool thrustBackward = sf::Keyboard::isKeyPressed(sf::Keyboard::Key::S) || sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Down);
        bool rotateLeft = sf::Keyboard::isKeyPressed(sf::Keyboard::Key::A) || sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Left);
        bool rotateRight = sf::Keyboard::isKeyPressed(sf::Keyboard::Key::D) || sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Right);
        bool fire = sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Space) || sf::Mouse::isButtonPressed(sf::Mouse::Button::Left);
        
        gameEngine.HandleInput(thrustForward, thrustBackward, rotateLeft, rotateRight, fire);
        
        // Update game state
        gameEngine.Update(deltaTime);
        
        // Clear window
        window.clear(sf::Color(0, 0, 20)); // Dark blue background
        
        // Draw stars (simple background)
        for (int i = 0; i < 100; ++i) {
            sf::CircleShape star(1.0f);
            star.setPosition({static_cast<float>(rand() % WINDOW_WIDTH), static_cast<float>(rand() % WINDOW_HEIGHT)});
            star.setFillColor(sf::Color(200, 200, 200, 100));
            window.draw(star);
        }
        
        // Update player info text
        auto localPlayer = gameEngine.GetLocalPlayer();
        auto remotePlayers = gameEngine.GetRemotePlayers();
        
        std::string infoText = "Player: " + playerName + "\n";
        infoText += "Health: " + std::to_string(static_cast<int>(localPlayer->GetHealth())) + "\n";
        infoText += "Position: (" + std::to_string(static_cast<int>(localPlayer->GetPosition().x)) + ", " +
                   std::to_string(static_cast<int>(localPlayer->GetPosition().y)) + ")\n";
        infoText += "Connected players: " + std::to_string(remotePlayers.size()) + "\n";
        
        playerInfoText.setString(infoText);
        window.draw(playerInfoText);
        
        // Display window
        window.display();
    }
    
    // Stop game engine
    gameEngine.Stop();
    
    return 0;
}