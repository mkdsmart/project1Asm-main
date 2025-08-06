#ifndef __PROJECT1_CPP__
#define __PROJECT1_CPP__

#include "project1.h"
#include <vector>
#include <string>
#include <unordered_map>
#include <map>
#include <iostream>
#include <sstream>
#include <fstream>

int main(int argc, char* argv[]) {
    if (argc < 4) // Checks that at least 3 arguments are given in command line
    {
        std::cerr << "Expected Usage:\n ./assemble infile1.asm infile2.asm ... infilek.asm staticmem_outfile.bin instructions_outfile.bin\n" << std::endl;
        exit(1);
    }

    /** Phase 1
     * Process all instructions, clean them of comments and whitespace
     * Determine the numbers for all static memory labels (in bytes)
     * Determine the line numbers of all instruction line labels (starting from 0)
     */

    std::unordered_map<std::string, int> staticLabels; // map for memory labels
    std::unordered_map<std::string, int> instructionLabels; // map for instruction labels 
    int static_memory_offset = 0; // track memory position starting from 0
    int instruction_line_number = 0; // track instruction line number starting from 0
    bool processingStaticMemory = false; // bool to determine if processing static memory or instructions
    std::vector<std::string> staticDirectives; // vector to store static directives, like .word or .asciiz
    std::vector<std::string> instructions; // Instructions list (added this line to declare instructions)
    
    // Initialize the inst.bin and static.bin files for the output
    std::ofstream inst_outfile, static_outfile;
    static_outfile.open(argv[argc - 2], std::ios::binary);
    if (!static_outfile) {
        std::cerr << "Error: could not open static memory output file: " << argv[argc - 2] << std::endl;
        exit(1);
    }

    inst_outfile.open(argv[argc - 1], std::ios::binary);
    if (!inst_outfile) {
        std::cerr << "Error: could not open instruction output file: " << argv[argc - 1] << std::endl;
        exit(1);
    }


    // For the asm input file:
    for (int i = 1; i < argc - 2; i++) {
        std::ifstream infile(argv[i]); // open the file for reading
        if (!infile) { // if file can't be opened, need to let the user know
            std::cerr << "Error: could not open file: " << argv[i] << std::endl;
            exit(1);
        }

        std::string str;
        while (getline(infile, str)) { // read line from input file
            str = clean(str); // remove comments, leading and trailing whitespace
            if (str == "") {
                continue; // skip empty lines
            }
            instructions.push_back(str); // Add instruction to list

            // Process static memory or instructions based on line content
            if (str[0] == '.') {
                continue; // skip lines that are section markers (.data, .text)
            }
            if (str == ".text" || str == ".globl main" || str == ".align 2") {
                continue; // Skip these special markers, repetitive with the part before
                          // but there was an issue before we couldn't figure out
            }

            // Checks if we're looking in static memory
            size_t wordPosition = str.find(".word");
            if (wordPosition != std::string::npos) {
                processingStaticMemory = true; // Start processing static memory
            }

            if (str[0] != '.' && wordPosition == std::string::npos) {
                processingStaticMemory = false; // Process instructions
            }
            

            // Fix for Checkpoint 1 - Checks for the future if instructions
            // will be replaced by 2
            if (!processingStaticMemory) {
                size_t colonPosition = str.find(':');
                if (colonPosition != std::string::npos) {
                    std::string label = str.substr(0, colonPosition);
                    instructionLabels[label] = instruction_line_number;
                    str = str.substr(colonPosition + 1); // Continue parsing after the label
                    str = clean(str); // Clean it again
                    if (str == "") continue;
                }
            
                std::vector<std::string> terms = split(str, WHITESPACE + ",()");
            
                if (terms.empty()) continue;
            
                std::string inst_type = terms[0];
                
                // Count how many real instructions this line produces
                if (inst_type == "blt" || inst_type == "bgt" || inst_type == "ble" || inst_type == "bge") {
                    instruction_line_number += 2;
                }
                else if (inst_type == "sge" || inst_type == "sle" || inst_type == "seq") {
                    instruction_line_number += 2;
                }
                else {
                    instruction_line_number += 1;
                }
            }
            else {
                // Process static memory labels
                size_t colonPosition = str.find(':');
                if (colonPosition != std::string::npos) {
                    std::string label = str.substr(0, colonPosition); // Get label
                    staticLabels[label] = static_memory_offset; // Map label to offset address

                    // Process static memory values (.word values, .asciiz strings, etc)
                    std::string valuesStr = str.substr(wordPosition + 6); // Get values after ".word"
                    std::vector<std::string> values = split(valuesStr, " "); // Split values
                    static_memory_offset += (values.size() * 4); // Each word takes 4 bytes

                    // Add values to static directives
                    for (const std::string& value : values) {
                        staticDirectives.push_back(value); // Store each value
                    }
                    continue;  // Move to next line
                }
            }

        }
        infile.close(); // Close the input file

        // MAY NOT WORK, NEED TO CHECK
        // std::string _END_OF_STATIC_MEMORY_ = "_END_OF_STATIC_MEMORY_"; 
        staticLabels["_END_OF_STATIC_MEMORY_"] = static_memory_offset;
    }

   
    /** Phase 2
     * Process all static memory, output to static memory file
     */

    for (std::string values : staticDirectives) {
        auto i = instructionLabels.find(values);  // Find the label in instructionLabels

        if (i != instructionLabels.end()) {
            // If the label is found, calculate the correct memory address and write it as binary
            int write = i->second << 2;  // Left shift to get the memory address
            write_binary(write, static_outfile);  // Write the memory address to the output file
        }
        else {
            // Not a label, so assume it's a value and convert it to an integer
            int write = std::stoi(values);  // Convert the value to an integer
            write_binary(write, static_outfile);  // Write the integer value to the output file
        }
    }

    /** Phase 3
     * Process all instructions and output to instruction memory file
     * This now includes all the instructions as per your request
     */
    int line_number = 0;  // Line number for instructions

    for (std::string inst : instructions) {
        std::vector<std::string> terms = split(inst, WHITESPACE + ",()");
        std::string inst_type = terms[0];

        // Skip labels and section markers
        if (inst.find(":") != std::string::npos || inst.find(".") != std::string::npos) {
            continue;  // Skip label lines or section markers (.data, .text, etc.)
        }

        // R-type instructions
        if (inst_type == "add") {
            int result = encode_Rtype(0, registers[terms[2]], registers[terms[3]], registers[terms[1]], 0, 32); // add
            write_binary(result, inst_outfile);
        }
        if (inst_type == "addi") {
            int result = encode_Itype(8, registers[terms[2]], registers[terms[1]], std::stoi(terms[3])); // addi
            write_binary(result, inst_outfile);
        }
        if (inst_type == "sub") {
            int result = encode_Rtype(0, registers[terms[2]], registers[terms[3]], registers[terms[1]], 0, 34); // sub
            write_binary(result, inst_outfile);
        }
        if (inst_type == "mult") {
            int result = encode_Rtype(0, registers[terms[1]], registers[terms[2]], 0, 0, 24); // mult
            write_binary(result, inst_outfile);
        }
        if (inst_type == "div") {
            int result = encode_Rtype(0, registers[terms[1]], registers[terms[2]], 0, 0, 26); // div
            write_binary(result, inst_outfile);
        }
        if (inst_type == "mfhi") {
            int result = encode_Rtype(0, 0, 0, registers[terms[1]], 0, 16); // mfhi
            write_binary(result, inst_outfile);
        }
        if (inst_type == "mflo") {
            int result = encode_Rtype(0, 0, 0, registers[terms[1]], 0, 18); // mflo
            write_binary(result, inst_outfile);
        }
        if (inst_type == "sll") {
            int shamt = std::stoi(terms[3]);
            int result = encode_Rtype(0, 0, registers[terms[2]], registers[terms[1]], shamt, 0); // sll
            write_binary(result, inst_outfile);
        }
        if (inst_type == "srl") {
            int shamt = std::stoi(terms[3]);
            int result = encode_Rtype(0, 0, registers[terms[2]], registers[terms[1]], shamt, 2); // srl
            write_binary(result, inst_outfile);
        }
        if (inst_type == "slt") {
            int result = encode_Rtype(0, registers[terms[2]], registers[terms[3]], registers[terms[1]], 0, 42); // slt
            write_binary(result, inst_outfile);
        }

        // I-type instructions
        if (inst_type == "lw") {
            int result = encode_Itype(35, registers[terms[3]], registers[terms[1]], std::stoi(terms[2])); // lw
            write_binary(result, inst_outfile);
        }
        if (inst_type == "sw") {
            int result = encode_Itype(43, registers[terms[3]], registers[terms[1]], std::stoi(terms[2])); // sw
            write_binary(result, inst_outfile);
        }
        if (inst_type == "beq") {
            int target_line = instructionLabels[terms[3]]; // Using instructionLabels
            int offset = target_line - (line_number + 1);
            int result = encode_Itype(4, registers[terms[1]], registers[terms[2]], offset); // beq
            write_binary(result, inst_outfile);
        }
        if (inst_type == "bne") {
            int target_line = instructionLabels[terms[3]]; // Using instructionLabels to find line
            int offset = target_line - (line_number + 1);
            int result = encode_Itype(5, registers[terms[1]], registers[terms[2]], offset); // bne
            write_binary(result, inst_outfile);
        }

        // J-type instructions
        if (inst_type == "j") {
            int address = instructionLabels[terms[1]]; // Using instructionLabels
            int result = (2 << 26) | (address & 0x3FFFFFF); // j
            write_binary(result, inst_outfile);
        }
        if (inst_type == "jal") {
            int address = instructionLabels[terms[1]]; // Using instructionLabels
            int result = (3 << 26) | (address & 0x3FFFFFF); // jal
            write_binary(result, inst_outfile);
        }
        if (inst_type == "jr") {
            int result = encode_Rtype(0, registers[terms[1]], 0, 0, 0, 8); // jr
            write_binary(result, inst_outfile);
        }
        if (inst_type == "jalr") {
            int rd = (terms.size() > 2) ? registers[terms[2]] : 31;
            int result = encode_Rtype(0, registers[terms[1]], 0, rd, 0, 9); // jalr
            write_binary(result, inst_outfile);
        }

        // Special instruction: syscall
        if (inst_type == "syscall") {
            int result = 0x0000d00c; // hex for syscall, wouldn't work for some reason the regular way
            write_binary(result, inst_outfile);
        }

        if(inst_type == "la") { 
            std::string constant = (terms[2]); 
            int term = staticLabels[constant];
            int result = encode_Itype(8, 0, registers[terms[1]], staticLabels[terms[2]]);
            write_binary(result, inst_outfile);
        }

    /**
     * Challenge Star Instructions
     * 1 Star Each - bge, bgt, ble, blt, mov, sge, sgt, sle, seq, sne
     * 1 Star per two - and/or, nor/xor, andi/ori, xori/lui
     * Total Stars: 14
     */

    // bge: Branch Greater or Equal
        if(inst_type == "bge") {
            int temp = encode_Rtype(0, registers[terms[2]], registers[terms[3]], 1, 0, 42);  // slt
            write_binary(temp, inst_outfile);
            int offset = instructionLabels[terms[3]] - line_number - 1;
            int result = encode_Itype(4, 1, 0, offset);  // beq
            write_binary(result, inst_outfile);
        }

        // bgt: Branch Greater Than
        if(inst_type == "bgt") {
            int temp = encode_Rtype(0, registers[terms[3]], registers[terms[2]], 1, 0, 42);  // slt
            write_binary(temp, inst_outfile);
            int offset = instructionLabels[terms[3]] - line_number - 1;
            int result = encode_Itype(5, 1, 0, offset);  // bne
            write_binary(result, inst_outfile);
        }

        // ble: Branch Less or Equal
        if(inst_type == "ble") {
            int temp = encode_Rtype(0, registers[terms[3]], registers[terms[2]], 1, 0, 42);  // slt
            write_binary(temp, inst_outfile);
            int offset = instructionLabels[terms[3]] - line_number - 1;
            int result = encode_Itype(4, 1, 0, offset);  // beq
            write_binary(result, inst_outfile);
        }

        // blt: Branch Less Than
        if(inst_type == "blt") {
            int temp = encode_Rtype(0, registers[terms[2]], registers[terms[3]], 1, 0, 42);  // slt
            write_binary(temp, inst_outfile);
            int offset = instructionLabels[terms[3]] - line_number - 1;
            int result = encode_Itype(5, 1, 0, offset);  // bne
            write_binary(result, inst_outfile);
        }

        // mov: move
        if(inst_type == "mov") {
            // Replace 'mov' with 'add $d, $s, $zero'
            int result = encode_Rtype(0, registers[terms[2]], 0, registers[terms[1]], 0, 32); // mov --> add
            write_binary(result, inst_outfile);
        }
        

        // and: and
        if (inst_type == "and") {
            int result = encode_Rtype(0, registers[terms[2]], registers[terms[3]], registers[terms[1]], 0, 36); // and
            write_binary(result, inst_outfile);
        }
        
        // or: or
        if (inst_type == "or") {
            int result = encode_Rtype(0, registers[terms[2]], registers[terms[3]], registers[terms[1]], 0, 37); // or
            write_binary(result, inst_outfile);
        }

        // nor
        if (inst_type == "nor") {
            int result = encode_Rtype(0, registers[terms[2]], registers[terms[3]], registers[terms[1]], 0, 39);
            write_binary(result, inst_outfile);
        }

        // xor
        if (inst_type == "xor") {
            int result = encode_Rtype(0, registers[terms[2]], registers[terms[3]], registers[terms[1]], 0,38);
            write_binary(result, inst_outfile);
        }

        // andi
        if(inst_type == "andi") { 
            int result = encode_Itype(12,registers[terms[2]],registers[terms[1]],std::stoi(terms[3]));
            write_binary(result, inst_outfile);
        }
        
        // ori
        if(inst_type == "ori") {
            int result = encode_Itype(13,registers[terms[2]],registers[terms[1]],std::stoi(terms[3]));
            write_binary(result, inst_outfile);
        }
        
        
        if(inst_type == "xori") {
            int result = encode_Itype(14,registers[terms[2]],registers[terms[1]],std::stoi(terms[3]));
            write_binary(result, inst_outfile);
        }

        // lui
        if(inst_type == "lui") {
            int result = encode_Itype(15,0,registers[terms[1]],std::stoi(terms[2]));
            write_binary(result, inst_outfile);
        } 

        // Set Greater Than or Equal
        if (inst_type == "sge") {
            // sge $d, $s, $t is the same as slt $d, $t, $s followed by a NOR to flip the result
            int temp = encode_Rtype(0, registers[terms[2]], registers[terms[3]], registers[terms[1]], 0, 42);  // slt
            int result = encode_Rtype(0, registers[terms[1]], registers[terms[1]], 0, 0, 39);  // nor $d, $d, $zero
            write_binary(temp, inst_outfile);  // Write first instruction
            write_binary(result, inst_outfile);  // Write second instruction (NOR)
        }
        
        // Set Greater Than
        if (inst_type == "sgt") {
            // sgt $d, $s, $t is made using slt $d, $t, $s
            int result = encode_Rtype(0, registers[terms[3]], registers[terms[2]], registers[terms[1]], 0, 42);
            write_binary(result, inst_outfile);
        }
        
        // Set Less Than or Equal
        if (inst_type == "sle") {
            // sle $d, $s, $t is made using slt $d, $s, $t and then NOR
            int temp = encode_Rtype(0, registers[terms[2]], registers[terms[3]], registers[terms[1]], 0, 42);  // slt
            int result = encode_Rtype(0, registers[terms[1]], registers[terms[1]], 0, 0, 39);  // nor $d, $d, $zero
            write_binary(temp, inst_outfile);  // Write first instruction
            write_binary(result, inst_outfile);  // Write second instruction (NOR)
        }
        
        // Set Equal
        if (inst_type == "seq") {
            // seq $d, $s, $t is made using XOR and then NOR to flip the result
            int temp = encode_Rtype(0, registers[terms[2]], registers[terms[3]], registers[terms[1]], 0, 38);  // xor
            int result = encode_Rtype(0, registers[terms[1]], registers[terms[1]], 0, 0, 39);  // nor $d, $d, $zero
            write_binary(temp, inst_outfile);
            write_binary(result, inst_outfile);
        }
        
        // Set Not Equal
        if (inst_type == "sne") {
            // sne $d, $s, $t is made using XOR
            int result = encode_Rtype(0, registers[terms[2]], registers[terms[3]], registers[terms[1]], 0, 38);  // xor
            write_binary(result, inst_outfile);
        }

        // increment the line number
        line_number++;
    }

    // Close output files
    inst_outfile.close();
    static_outfile.close();

    return 0;
}

#endif



// Go back into phase 1 and check if its any instructions that get turned into 2 lines
// and account for the 