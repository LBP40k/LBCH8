#include <SFML/Graphics.hpp>
#include "CPU.h"
#include <vector>
#include <iostream>
#include <cstdlib>
#include <ctime>
#include <chrono>
#include <map>



void handleKeyPresses(CPU& chip8, const sf::Event& event)
{
    static const std::unordered_map<sf::Keyboard::Key, uint8_t> keymap = {
        {sf::Keyboard::Key::Num1, 0x1},
        {sf::Keyboard::Key::Num2, 0x2},
        {sf::Keyboard::Key::Num3, 0x3},
        {sf::Keyboard::Key::Num4, 0xC},
        {sf::Keyboard::Key::Q,    0x4},
        {sf::Keyboard::Key::W,    0x5},
        {sf::Keyboard::Key::E,    0x6},
        {sf::Keyboard::Key::R,    0xD},
        {sf::Keyboard::Key::A,    0x7},
        {sf::Keyboard::Key::S,    0x8},
        {sf::Keyboard::Key::D,    0x9},
        {sf::Keyboard::Key::F,    0xE},
        {sf::Keyboard::Key::Z,    0xA},
        {sf::Keyboard::Key::X,    0x0},
        {sf::Keyboard::Key::C,    0xB},
        {sf::Keyboard::Key::V,    0xF},
    };

    if (event.is<sf::Event::KeyPressed>())
    {
        if (const auto* key = event.getIf<sf::Event::KeyPressed>())
        {
            auto it = keymap.find(key->code);
            if (it != keymap.end())
            {
                chip8.pressKey(it->second);
                std::cout << "key pressed\n";
            }
                
        }
    }
    else if (event.is<sf::Event::KeyReleased>())
    {
        if (const auto* key = event.getIf<sf::Event::KeyReleased>())
        {
            auto it = keymap.find(key->code);
            if (it != keymap.end())
            {
                chip8.releaseKey(it->second);
                std::cout << "key released\n";
            }
                
        }
    }
}

void displayKeypad(const CPU& chip8, sf::RenderWindow& window)
{
    constexpr float keySize = 11.f;
    constexpr float spacing = 12.f;
    constexpr float startX = 10.f;
    constexpr float startY = 10.f;

    static constexpr uint8_t keypadLayout[16] = {
        0x1, 0x2, 0x3, 0xC,
        0x4, 0x5, 0x6, 0xD,
        0x7, 0x8, 0x9, 0xE,
        0xA, 0x0, 0xB, 0xF
    };

    for (int i = 0; i < 16; i++)
    {
        uint8_t key = keypadLayout[i];
        bool keyOn = chip8.keypad[key];

        sf::RectangleShape rect(sf::Vector2f(keySize, keySize));

        int x = i % 4;
        int y = i / 4;

        rect.setPosition({
            startX + x * spacing,
            startY + y * spacing
            });

        rect.setFillColor(keyOn ? sf::Color::Cyan : sf::Color::Blue);
        window.draw(rect);
    }
}






int main()
{
    auto start = std::chrono::high_resolution_clock::now();

    std::srand(static_cast<unsigned int>(std::time(nullptr)));
    

    CPU chip8;
    chip8.loadROM("Roms/5-quirks.ch8");

    unsigned int width = 832;
    unsigned int height = 608;
    
    sf::RenderWindow window(sf::VideoMode({ width, height }), "LBCH8");
    
    

    sf::Image image;
    image.resize({width, height });

    sf::Texture texture(image.getSize());

    sf::Sprite sprite(texture);

    


    while (window.isOpen())
    {
        
        while (const std::optional event = window.pollEvent())
        {
            
            if (event->is<sf::Event::Closed>())
                window.close();
            handleKeyPresses(chip8, *event);
        }
        

        int scaleX = width / 64;
        int scaleY = height / 32;
        std::vector<uint8_t> pixels(width * height * 4);
        
        std::fill(pixels.begin(), pixels.end(), 0);

        for (int y = 0; y < 32; y++)
        {
            for (int x = 0; x < 64; x++)
            {
                if (!chip8.display[y * 64 + x])
                    continue;

                // draw scaled block
                for (int dy = 0; dy < scaleY; dy++)
                {
                    for (int dx = 0; dx < scaleX; dx++)
                    {
                        int px = x * scaleX + dx;
                        int py = y * scaleY + dy;

                        int index = (py * width + px) * 4;

                        pixels[index + 0] = 255; // R
                        pixels[index + 1] = 255; // G
                        pixels[index + 2] = 255; // B
                        pixels[index + 3] = 255; // A
                    }
                }
            }
        }

        
        auto end = std::chrono::high_resolution_clock::now();
        std::chrono::duration<double, std::milli> elapsed_ms = end - start;

        if (elapsed_ms.count() >= 16.67)
        {
            start = end;
            chip8.delayTimer--;
            if (chip8.delayTimer < 0)
            {
                chip8.delayTimer = 0;
            }
            chip8.soundTimer--;
            if (chip8.soundTimer < 0)
            {
                chip8.soundTimer = 0;
            }
        }
        
        


        texture.update(pixels.data());
        
        window.clear(sf::Color::Black);
        constexpr int CYCLES_PER_FRAME = 10;

        for (int i = 0; i < CYCLES_PER_FRAME; i++)
        {
            chip8.runCycle();
        }
        displayKeypad(chip8, window);

        
        window.draw(sprite);

        window.display();
    }
}