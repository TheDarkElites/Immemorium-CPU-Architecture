//Names: Owen Ungaro and George Oliynyk
//Pledge: I pledge my honor that I have abided by the Stevens Honor System.
#include <iostream>
#include <sstream>
#include <fstream>
#include <vector>
#include <string>
#include <iomanip>
#include <unordered_map>
#include <algorithm>


using namespace std;

class Assembler {
    private:
        unordered_map<string, string> instructionKey = {
            {"MOV", "10000010"}, //MOV
            {"ADD", "00000010"}, //ADD
            {"SUB", "00001010"}, //SUB
            {"LDR", "01010011"}, //LDR
            {"STR", "00100001"}   //STR
        };

        unordered_map<string, string> addressKey;

        string regToBinary(const string& reg, int binSize = 2) {
            int regNum = stoi(reg.substr(1)); //gets reg number
            int index = binSize-1; //gets size of binary (will be diff depending on register)
            string binary(binSize, '0'); //fills binary strng with appropriate amount of zeros

            while(regNum > 0 && index >= 0) {
                binary[index--] = '0' + (regNum%2);
                regNum/=2;
            }
            //cout << binary << endl;
            return binary;
        }

        string convertToTwosComplement(int val, int bitSize) {
            // Convert integer to binary
            string binary(bitSize, '0');
            int absVal = abs(val);

            for (int i = bitSize - 1; i >= 0 && absVal > 0; i--) {
                binary[i] = '0' + (absVal % 2);
                absVal /= 2;
            }

            if (val >= 0) {
                return binary;
            }
            for (int i = 0; i < bitSize; i++) {
                binary[i] = (binary[i] == '0') ? '1' : '0';
            }

            for (int i = bitSize - 1; i >= 0; i--) {
                if (binary[i] == '0') {
                    binary[i] = '1';
                    break;
                }
                binary[i] = '0';
            }

            return binary;
        }


        string binaryToHexadecimal(const string& binary) {
            stringstream hexadecimalStream;
            string paddedBinary = binary;

            //makes sure its a multiple of 4
            while(paddedBinary.size()%4 != 0) {
                paddedBinary = '0' + paddedBinary;
            }

            for(size_t i = 0; i < paddedBinary.size(); i+=4) {
                string nib = paddedBinary.substr(i, 4);
                int hexVal = 0;

                for (char bit : nib) {
                    hexVal = (hexVal << 1)+(bit-'0');
                }
                hexadecimalStream << hex << uppercase << hexVal;
            }
            cout << hexadecimalStream.str() << endl;
            return hexadecimalStream.str();
        }

    public:
        bool processFile(const string& filename) {
            ifstream inputFile(filename);
            if(!inputFile) {
                cerr << "Error opening input file." << endl;
                return false;
            }

            ofstream outputFile("output_machine_code.txt");
            if(!outputFile) {
                cerr << "Error opening output file." << endl;
                return false;
            }

            outputFile << "v3.0 hex words addressed" << endl;

            // Declare and initialize required variables
            string addresses[32];
            vector<string> entries(32*8, "000000");
            int currentAddressIndex = 0;
            int currentEntryCount = 0;

            // Prepend initial MOV instructions
            vector<string> initialInstructions = {
                "MOV X0 0",
                "MOV X1 0",
                "MOV X2 0",
                "MOV X3 0"
            };
            for(const auto& instr : initialInstructions) {
                string binary = parseInstruction(instr);
                if(binary.empty()) {
                    continue; //skip
                }
                string hex = binaryToHexadecimal(binary);
                entries[currentAddressIndex*8+currentEntryCount] = hex;
                currentEntryCount++;
                if(currentEntryCount == 8) {
                    currentAddressIndex++;
                    currentEntryCount = 0;
                }
            }

            //address
            for(int i = 0; i < 32; i++) {
                stringstream ss;
                ss << setw(2) << setfill('0') << hex << uppercase << i * 8;
                addresses[i] = ss.str();
            }

            string line, hex;
            while(getline(inputFile, line)) {
                if(line.empty()) {
                    continue;
                }

                string binary = parseInstruction(line);
                if(binary.empty()) {
                    continue; //skip
                }
                hex = binaryToHexadecimal(binary);
                if(currentAddressIndex < 32) {
                    entries[currentAddressIndex*8+currentEntryCount] = hex;
                    currentEntryCount++;

                    if(currentEntryCount == 8) {
                        currentAddressIndex++;
                        currentEntryCount = 0;
                    }
                }
            }

            for(int i = 0; i < 32; i++) {
                outputFile << addresses[i] << ": ";
                for(int j = 0; j < 8; j++) {
                    outputFile << entries[i * 8 + j];
                    if(j < 7) {
                        outputFile << " ";
                    }
                }
                outputFile << endl;
            }
            inputFile.close();
            outputFile.close();
            return true;
        }





        string parseInstruction(const string& inputFileContent) {
            stringstream ss(inputFileContent);
            string inputInstruction, inputTargetRegister, inputRegister1, inputRegister2OrImm;
            ss >> inputInstruction;

            if(inputInstruction=="MOV") {
                ss >> inputTargetRegister >> inputRegister2OrImm;
                inputRegister1 = "00";
            } else {
                ss >> inputTargetRegister >> inputRegister1 >> inputRegister2OrImm;
            }

            if(instructionKey.find(inputInstruction) == instructionKey.end()) {
                cerr << "Unknown instruction: " << inputInstruction << endl;
                return "";
            }

            string opcodeInstruction = instructionKey[inputInstruction];
            string binaryTargetRegister = regToBinary(inputTargetRegister);
            string binaryRegister1 = regToBinary(inputRegister1);

            string binaryRegister2orImmediateNum;
//            cout << "opCode: " << opcodeInstruction << endl;
//            cout << "target: " << binaryTargetRegister << endl;
//            cout << "reg1: " << binaryRegister1 << endl;

           if (isdigit(inputRegister2OrImm[0]) || inputRegister2OrImm[0] == '-') {
               int immValue = stoi(inputRegister2OrImm);
               binaryRegister2orImmediateNum = convertToTwosComplement(immValue, 12);
               opcodeInstruction[5] = '1'; //Set ALUsrc=1 for immediate
           } else {
               binaryRegister2orImmediateNum = regToBinary(inputRegister2OrImm, 2) + string(10, '0');
           }

//           cout << "reg2/imm: " << binaryRegister2orImmediateNum << endl;

            string binary = opcodeInstruction+binaryRegister2orImmediateNum+binaryRegister1+binaryTargetRegister;
            cout << binary << endl;
            return binary;
        }
};

int main(int argc, char* argv[]) {
    if(argc != 2) {
        cerr << "Usage: " << argv[0] << " <input_file>" << endl;
        return 1;
    }
    Assembler assembler;

    if(!assembler.processFile(argv[1])) {
        return 1;
    }

    cout << "Assembly successful." << endl;
    return 0;
}