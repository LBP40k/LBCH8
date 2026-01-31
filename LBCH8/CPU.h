#pragma once
#include <cstdint>
#include <algorithm>
#include <vector>
#include <string>
#include <fstream>
#include <filesystem>
#include <iostream>
#include <cstdlib>
#include <ctime>

class CPU
{
public:
	CPU();
	void pressKey(uint8_t hexVal);
	void releaseKey(uint8_t hexVal);
	void decodeOpcode(uint16_t opcode);
	uint16_t fetchOpcode();
	void drawSprite(uint8_t x, uint8_t y, uint8_t height);
	void loadROM(const std::string& filePath);

	void runCycle();

	uint16_t opcode;
	bool display[64 * 32];
	uint8_t delayTimer;
	uint8_t soundTimer;
	bool keypad[16] = { false };
private:
	uint8_t memory[4096] = {};
	
	std::vector<uint16_t> stack;

	uint8_t waitingRegister;
	uint8_t V[16];

	uint16_t I;

	
	bool waitingForInput = false;

	
	
	uint16_t SP;
	uint16_t PC;
};

