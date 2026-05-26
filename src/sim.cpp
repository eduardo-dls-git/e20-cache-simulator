/*
CS-UY 2214
Adapted from Jeff Epstein
Starter code for E20 simulator
sim.cpp
*/

#include <cmath>
#include <cstddef>
#include <iostream>
#include <new>
#include <string>
#include <vector>
#include <fstream>
#include <iomanip>
#include <regex>
#include <cstdint>
#include <cstdlib>

using namespace std;

// Some helpful constant values that we'll be using.
size_t const static NUM_REGS = 8;
size_t const static MEM_SIZE = 1<<13;
size_t const static REG_SIZE = 1<<16;

/*
    Loads an E20 machine code file into the list
    provided by mem. We assume that mem is
    large enough to hold the values in the machine
    code file.

    @param f Open file to read from
    @param mem Array represetnting memory into which to read program
*/
void load_machine_code(ifstream &f, unsigned mem[]) {
    regex machine_code_re("^ram\\[(\\d+)\\] = 16'b(\\d+);.*$");
    size_t expectedaddr = 0;
    string line;
    while (getline(f, line)) {
        smatch sm;
        if (!regex_match(line, sm, machine_code_re)) {
            cerr << "Can't parse line: " << line << endl;
            exit(1);
        }
        size_t addr = stoi(sm[1], nullptr, 10);
        unsigned instr = stoi(sm[2], nullptr, 2);
        if (addr != expectedaddr) {
            cerr << "Memory addresses encountered out of sequence: " << addr << endl;
            exit(1);
        }
        if (addr >= MEM_SIZE) {
            cerr << "Program too big for memory" << endl;
            exit(1);
        }
        expectedaddr ++;
        mem[addr] = instr;
    }
}

/*
    Prints the current state of the simulator, including
    the current program counter, the current register values,
    and the first memquantity elements of memory.

    @param pc The final value of the program counter
    @param regs Final value of all registers
    @param memory Final value of memory
    @param memquantity How many words of memory to dump
*/
void print_state(unsigned pc, unsigned regs[], unsigned memory[], size_t memquantity) {
    cout << setfill(' ');
    cout << "Final state:" << endl;
    cout << "\tpc=" <<setw(5)<< pc << endl;

    for (size_t reg=0; reg<NUM_REGS; reg++)
        cout << "\t$" << reg << "="<<setw(5)<<regs[reg]<<endl;

    cout << setfill('0');
    bool cr = false;
    for (size_t count=0; count<memquantity; count++) {
        cout << hex << setw(4) << memory[count] << " ";
        cr = true;
        if (count % 8 == 7) {
            cout << endl;
            cr = false;
        }
    }
    if (cr)
        cout << endl;
}

int seven_bit_negative(unsigned imm){
    int new_imm = 0;
    if(1 == (imm & 1)){
        new_imm += pow(2,0);
        
    }if (2 == (imm & 2)) {
        new_imm += pow(2,1);
        
    }if (4 == (imm & 4)) {
        new_imm += pow(2,2);
        
    } if (8 == (imm & 8)) {
        new_imm += pow(2,3);
        
    }if (16 == (imm & 16)) {
        new_imm += pow(2,4);
        
    }if (32 == (imm & 32)) {
        new_imm += pow(2,5);
        
    }
    return new_imm -= 64;
}

/*function excetude intruction for three_reg_instr*/
void three_reg_instr(unsigned& pc, unsigned regs[],unsigned instr){
    //check the final part to know

    //write an if for 'add'
    if (0b0000 == (instr & 0b1111)){
        unsigned srcA = (instr & 7168) >> 10;
        unsigned srcB = (instr & 896) >> 7;
        unsigned Dst = (instr & 112) >> 4;
        regs[Dst] = regs[srcA] + regs[srcB];
        pc += 1;
    
    //write an if for 'sub'
    }else if(0b0001 == (instr & 0b1111)) {
        unsigned srcA = (instr & 7168) >> 10;
        unsigned srcB = (instr & 896) >> 7;
        unsigned Dst = (instr & 112) >> 4;
        uint16_t result = regs[srcA] - regs[srcB];
        regs[Dst] = result;
        pc += 1;
        
    
    //write an if for 'or'
    }else if (0b0010 == (instr & 0b1111)) {
        unsigned srcA = (instr & 7168) >> 10;
        unsigned srcB = (instr & 896) >> 7;
        unsigned Dst = (instr & 112) >> 4;
        regs[Dst] = regs[srcA] | regs[srcB];
        pc += 1;
    
    //write an if for 'and'
    }else if (0b0011 == (instr & 0b1111)) {
        unsigned srcA = (instr & 7168) >> 10;
        unsigned srcB = (instr & 896) >> 7;
        unsigned Dst = (instr & 112) >> 4;
        regs[Dst] = regs[srcA] & regs[srcB];
        pc += 1;
    
    //write an if for 'stl'
    }else if (0b0100 == (instr & 0b1111)){
        unsigned srcA = (instr & 7168) >> 10;
        unsigned srcB = (instr & 896) >> 7;
        unsigned Dst = (instr & 112) >> 4;
        if (regs[srcA] < regs[srcB]){
            regs[Dst] = 1;
        }else{
            regs[Dst] = 0;
        }
        pc += 1;
     
    //for 'jr'
    }else{
        unsigned srcA = (instr & 7168) >> 10;
        pc = regs[srcA];
    }

    

}

/*function excetude intruction for two_reg_instr*/
void two_reg_instr(unsigned& pc, unsigned regs[], unsigned instr,unsigned memory[]){
   
    //addi:
    if(0b001 == (instr >> 13)){
        unsigned srcA = (instr & 7168) >> 10;
        unsigned srcB = (instr & 896) >> 7;
        
        int imm;
        if(0b1000000 == ((instr & 127) & 64)){
            imm = seven_bit_negative((instr & 127));
        }else{
            imm = (instr & 127);
        }
        regs[srcB] = regs[srcA] + imm;
        pc += 1;
    //slti
    }else if(0b111 == (instr >> 13)){
        unsigned srcA = (instr & 7168) >> 10;
        unsigned srcB = (instr & 896) >> 7;
        unsigned imm = (instr & 127);
        if(regs[srcA] < imm){
            regs[srcB] = 1;
        }else{
            regs[srcB] = 0;
        }
        pc += 1;
    //lw
    }else if (0b100 == (instr >> 13)) {
        unsigned srcA = (instr & 7168) >> 10;
        unsigned srcB = (instr & 896) >> 7;
        unsigned imm = (instr & 127);
        regs[srcB] = memory[regs[srcA] + imm];
        pc += 1;
    //sw
    } else if (0b101 == (instr >> 13)) {
        unsigned srcA = (instr & 7168) >> 10;
        unsigned srcB = (instr & 896) >> 7;
        unsigned imm = (instr & 127);
        memory[regs[srcA] + imm] = regs[srcB]; 
        pc += 1;
    //jeq
    } else if (0b110 == (instr >> 13)) {
        unsigned srcA = (instr & 7168) >> 10;
        unsigned srcB = (instr & 896) >> 7;
        int imm;
        if(0b1000000 == ((instr & 127) & 64)){
            imm = seven_bit_negative((instr & 127));
        }else{
            imm = (instr & 127);
        }
        if(regs[srcA] == regs[srcB]){
            pc = (pc + imm + 1);
        }else{
            pc += 1;
        }
    
    }


    
    
}

/*function excetude intruction for no_reg_instr*/
void no_reg_instr(bool& halt, unsigned& pc, unsigned regs[],unsigned instr){


    unsigned target  = (instr & 8191);
    if(target == pc){
        halt = true;
    }

    //if not j
    if(0b010 == (instr >> 13)){
        pc = (instr & 8191);
    }else{
        regs[7] = pc + 1;
        pc = (instr & 8191);
    }

    
    
}

/**
    Main function
    Takes command-line args as documented below
*/
int main(int argc, char *argv[]) {
    /*
        Parse the command-line arguments
    */
    char *filename = nullptr;
    bool do_help = false;
    bool arg_error = false;
    for (int i=1; i<argc; i++) {
        string arg(argv[i]);
        if (arg.rfind("-",0)==0) {
            if (arg== "-h" || arg == "--help")
                do_help = true;
            else
                arg_error = true;
        } else {
            if (filename == nullptr)
                filename = argv[i];
            else
                arg_error = true;
        }
    }
    /* Display error message if appropriate */
    if (arg_error || do_help || filename == nullptr) {
        cerr << "usage " << argv[0] << " [-h] filename" << endl << endl;
        cerr << "Simulate E20 machine" << endl << endl;
        cerr << "positional arguments:" << endl;
        cerr << "  filename    The file containing machine code, typically with .bin suffix" << endl<<endl;
        cerr << "optional arguments:"<<endl;
        cerr << "  -h, --help  show this help message and exit"<<endl;
        return 1;
    }

    ifstream f(filename);
    if (!f.is_open()) {
        cerr << "Can't open file "<<filename<<endl;
        return 1;
    }
    // TODO: your code here. Load f and parse using load_machine_code
    
    unsigned memory[MEM_SIZE];
    load_machine_code(f, memory);

    // TODO: your code here. Do simulation.
    
    unsigned  instr;
    uint16_t opcode;
    unsigned reg[NUM_REGS];
    unsigned pc;

    /**
    for (i = 0; i < MEM_SIZE; i++){
        instr = memory[i];
        opcode = (instr >> 13);
        if (opcode == 0b000){
            three_reg_instr(pc,reg,instr);
        } else if(opcode == 0b111 || opcode == 0b100|| opcode == 0b101|| opcode == 0b110|| opcode == 0b001){
            two_reg_instr(pc,reg, instr,memory);
        }else{
            no_reg_instr(pc,reg, instr);
        }

    }
    **/

    bool halt = false;
    while(halt == false && pc < MEM_SIZE){
        instr = memory[pc];
        opcode = (instr >> 13);
        if (opcode == 0b000){
            three_reg_instr(pc,reg,instr);
        } else if(opcode == 0b111 || opcode == 0b100|| opcode == 0b101|| opcode == 0b110|| opcode == 0b001){
            two_reg_instr(pc,reg, instr,memory);
        }else{
            no_reg_instr(halt,pc,reg, instr);
        }
    }

    // TODO: your code here. print the final state of the simulator before ending, using print_state

    size_t const static new_mem = 1<<7;

    print_state(pc, reg, memory, new_mem);
    
    return 0;
}
//ra0Eequ6ucie6Jei0koh6phishohm9
