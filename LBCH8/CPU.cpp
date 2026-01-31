#include "CPU.h"
#include <cstdio>



CPU::CPU()
{
	I = 0;
	PC = 0x200;
	SP = -1;
	delayTimer = 0;
	soundTimer = 0;

	std::vector<uint8_t> fontset = {
		0xF0, 0x90, 0x90, 0x90, 0xF0, // 0
		0x20, 0x60, 0x20, 0x20, 0x70, // 1
		0xF0, 0x10, 0xF0, 0x80, 0xF0, // 2
		0xF0, 0x10, 0xF0, 0x10, 0xF0, // 3
		0x90, 0x90, 0xF0, 0x10, 0x10, // 4
		0xF0, 0x80, 0xF0, 0x10, 0xF0, // 5
		0xF0, 0x80, 0xF0, 0x90, 0xF0, // 6
		0xF0, 0x10, 0x20, 0x40, 0x40, // 7
		0xF0, 0x90, 0xF0, 0x90, 0xF0, // 8
		0xF0, 0x90, 0xF0, 0x10, 0xF0, // 9
		0xF0, 0x90, 0xF0, 0x90, 0x90, // A
		0xE0, 0x90, 0xE0, 0x90, 0xE0, // B
		0xF0, 0x80, 0x80, 0x80, 0xF0, // C
		0xE0, 0x90, 0x90, 0x90, 0xE0, // D
		0xF0, 0x80, 0xF0, 0x80, 0xF0, // E
		0xF0, 0x80, 0xF0, 0x80, 0x80  // F
	};

	for (int i = 0; i < fontset.size(); i++)
	{
		memory[0x50 + i] = fontset[i];
	}

	for (int i = 0; i < 16; i++)
	{
		V[i] = 0;
	}

	for (int i = 0; i < 64 * 32; i++)
	{
		display[i] = false;
	}


}

void CPU::pressKey(uint8_t key)
{
	keypad[key] = true;

	if (waitingForInput)
	{
		V[waitingRegister] = key;
		waitingForInput = false;
		PC += 2;
	}
}


void CPU::releaseKey(uint8_t hexVal)
{
	keypad[hexVal] = false;
}

uint16_t CPU::fetchOpcode()
{
	return ((memory[PC] << 8) | memory[PC+1]);
}

void CPU::loadROM(const std::string& filePath)
{
	std::ifstream file(filePath, std::ios::binary | std::ios::ate);
	if (!file)
	{
		std::cerr << "Error: Unable to open file " << filePath << "\n";
		return;
	}

	std::streamsize fileSize = file.tellg();
	file.seekg(0, std::ios::beg);

	if (0x200 + fileSize > 4096)
	{
		std::cerr << "Error: ROM too large\n";
		return;
	}

	std::vector<uint8_t> buffer(fileSize);

	if (!file.read(reinterpret_cast<char*>(buffer.data()), fileSize))
	{
		std::cerr << "Error: Failed to read ROM\n";
		return;
	}

	for (size_t i = 0; i < buffer.size(); i++)
	{
		memory[0x200 + i] = buffer[i];
		
		printf("Loaded: 0x%02X\n", buffer[i]);
	}
}


void CPU::runCycle()
{
	if (!waitingForInput)
	{
		uint16_t opcode = CPU::fetchOpcode();

		CPU::decodeOpcode(opcode);
	}
	
}

bool carryOccured(uint8_t initial, uint8_t final)
{
	return final < initial;
}

bool borrowOccured(uint8_t initial, uint8_t final)
{
	return final > initial;
}

void CPU::decodeOpcode(uint16_t opcode)
{
	printf(
    "PC=%03X OPCODE=%04X I=%03X | "
    "V0=%02X V1=%02X V2=%02X V3=%02X "
    "V4=%02X V5=%02X V6=%02X V7=%02X "
    "VF=%02X\n",
    PC,
    opcode,
    I,
    V[0], V[1], V[2], V[3],
    V[4], V[5], V[6], V[7],
    V[0xF]
);
	uint16_t NNN = opcode & 0x0FFF;
	uint8_t NN = opcode & 0x00FF;
	uint8_t N = opcode & 0x000F;
	uint8_t X = (opcode & 0x0F00) >> 8;
	uint8_t Y = (opcode & 0x00F0) >> 4;

	

	switch (opcode & 0xF000)
	{
	case 0x0000:
		switch (opcode & 0x00FF)
		{
			case 0xE0: //Clear the screen
				for (int i = 0; i < (64 * 32); i++)
				{
					display[i] = false;
				}
				PC += 2;
				break;
			case 0x00EE: // RETURN
				PC = stack.back();
				stack.pop_back();
				break;
		}
		break;
	case 0x1000: //Jump to NNN
		PC = NNN;
		break;
	case 0x2000: // CALL
		stack.push_back(PC + 2);
		PC = NNN;
		break;
	case 0x3000:
		if (V[X] == NN)
		{
			PC += 4;
		}
		else
		{
			PC += 2;
		}
		break;
	case 0x4000:
		if (V[X] != NN)
		{
			PC += 4;
		}
		else
		{
			PC += 2;
		}
		break;
	case 0x5000:
		if (V[X] != V[Y])
		{
			PC += 4;
		}
		else
		{
			PC += 2;
		}
		break;
	case 0x6000: //set register V[X] to NN
		V[X] = NN;
		PC += 2;
		break;
	case 0x7000: //Add NN to register VX
		V[X] += NN;
		PC += 2;
		break;
	case 0x8000:
		switch (opcode & 0x000F)
		{
		case 0x0: V[X] = V[Y]; break;
		case 0x1: V[X] |= V[Y]; break;
		case 0x2: V[X] &= V[Y]; break;
		case 0x3: V[X] ^= V[Y]; break;
		case 0x4: {
			uint8_t initial = V[X];
			V[X] = V[X] + V[Y];
			if (V[X] < initial)
			{
				V[0xF] = 1;
			}
			else
			{
				V[0xF] = 0;
			}
			break;
		}
		case 0x5: {
			uint16_t widerResult = (uint16_t)V[X] - (uint16_t)V[Y];
			V[X] = V[X] - V[Y];
			if (V[X] != widerResult)
			{
				V[0xF] = 0;
			}
			else
			{
				V[0xF] = 1;
			}

			break;
		}
		case 0x6: { 
			V[X] = V[Y];
			uint8_t initial = V[X];
			
			
			V[X] = V[X] >> 1;
			V[0xF] = initial & 0x01;
			break;
		}
		case 0x7: { 
			uint16_t widerResult = (uint16_t)V[Y] - (uint16_t)V[X];
			uint8_t initial = V[X];
			V[X] = V[Y] - V[X];
			if (V[X] != widerResult)
			{
				V[0xF] = 0;
			}
			else
			{
				V[0xF] = 1;
			}
			
			break;
		}
		case 0xE: {
			V[X] = V[Y];
			uint8_t initial = V[X];
			
			
			V[X] = V[X] << 1;
			V[0xF] = (initial >> 7) & 1;
			break;
		}
		}
		PC += 2;
		break;

	case 0x9000:
		if (V[X] != V[Y])
		{
			PC += 4;
		}
		else
		{
			PC += 2;
		}
		break;
	case 0xA000: 
		I = NNN;
		PC += 2;
		break;
	case 0xB000:
		PC = NNN + V[0x0];
		break;
	case 0xC000:
		V[X] = ((std::rand() % 255) + 1) & NN;
		PC += 2;
		break;
	case 0xD000: // Draw a sprite at position VX, VY with N bytes of sprite data starting at the address stored in I | Set VF to 01 if any set pixels are changed to unset, and 00 otherwise
		drawSprite(V[X], V[Y], N);
		PC += 2;
		break;
	case 0xE000:
		switch (opcode & 0x00FF)
		{
		case 0x009E:
			if (keypad[V[X]])
			{
				PC += 4;
			}
			else
			{
				PC += 2;
			}
			break;
		case 0x00A1:
			if (!keypad[V[X]])
			{
				PC += 4;
			}
			else
			{
				PC += 2;
			}
			break;
		}
		break;
	case 0xF000:
		switch (opcode & 0x00FF)
		{
		case 0x07:
			V[X] = delayTimer;
			PC += 2;
			break;
		case 0x0A:
			waitingForInput = true;
			waitingRegister = X;
			break;
		case 0x15:
			delayTimer = V[X];
			PC += 2;
			break;
		case 0x18:
			soundTimer = V[X];
			PC += 2;
			break;
		case 0x1E: 
			I += V[X]; 
			PC += 2;
			break;

		case 0x29:
			I = 0x50 + (V[X] * 5);
			PC += 2;
			break;
		case 0x33: {
			uint8_t thirdDigit = V[X] % 10;
			uint8_t secondDigit = (V[X] / 10) % 10;
			uint8_t firstDigit = (V[X] / 100) % 10;

			memory[I] = firstDigit;
			memory[I + 1] = secondDigit;
			memory[I + 2] = thirdDigit;

			PC += 2;

			break;
		}
		case 0x55: {
			for (int i = 0; i <= X; i++)
				memory[I + i] = V[i];

			PC += 2;
			break;
		}
		case 0x65: {
			for (int i = 0; i <= X; i++)
				V[i] = memory[I + i];

			PC += 2;
			break;
		}
		}
		break;
	}

}

void CPU::drawSprite(uint8_t x, uint8_t y, uint8_t height)
{
    V[0xF] = 0;

    for (int row = 0; row < height; row++)
    {
        uint8_t spriteByte = memory[I + row];

        for (int col = 0; col < 8; col++)
        {
            
            if ((spriteByte & (0x80 >> col)) != 0)
            {
                int px = (x + col) % 64;
                int py = (y + row) % 32;
                int index = py * 64 + px;

                
                if (display[index])
                {
                    V[0xF] = 1;
                }

                
                display[index] ^= 1;
            }
        }
    }
}


