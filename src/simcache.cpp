/*
CS-UY 2214
Adapted from Jeff Epstein
Starter code for E20 cache Simulator
simcache.cpp
*/

#include <cstddef>
#include <iostream>
#include <iterator>
#include <cmath>
#include <regex>
#include <string>
#include <vector>
#include <fstream>
#include <limits>
#include <iomanip>

using namespace std;

// Some helpful constant values that we'll be using.
size_t const static NUM_REGS = 8;
size_t const static MEM_SIZE = 1<<13;
size_t const static REG_SIZE = 1<<16;




struct Block{
    int tag;
    bool valid;
    int LRU;
};

struct Cache{
    vector<int> blocksize;
    vector<int> associativity;
    vector<int> rows;
    
    vector<vector<vector<Block>>> data;

};

/*
    Loads an E20 machine code file into the list
    provided by mem. We assume that mem is
    large enough to hold the values in the machine
    code file.

    @param f Open file to read from
    @param mem Array represetnting memory into which to read program
*/
void load_machine_code(ifstream &f, uint16_t mem[]) {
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
void print_state(uint16_t &pc, uint16_t regs[], uint16_t memory[], size_t memquantity) {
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

/*This function is able to take a negative immediate value by identifying if the 7 bits is 1 and then running it throught this function
to find which bit are on and which are off , it then add them to the nem immediate value and subtract it by -64 to get the negative value back*/
int seven_bit_negative(int16_t imm){
    //Intialize New Imm value
    int16_t new_imm = 0;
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
void three_reg_instr(uint16_t &pc, uint16_t regs[],uint16_t instr){
    
    //run instruction for the 'add' opcode
    if (0b0000 == (instr & 0b1111)){
        unsigned srcA = (instr & 7168) >> 10;
        unsigned srcB = (instr & 896) >> 7;
        unsigned Dst = (instr & 112) >> 4;
        regs[Dst] = regs[srcA] + regs[srcB];
        if(Dst == 0){ regs[Dst] = 0;}
        pc += 1;
    
    //run instruction for the 'sub' opcode
    }else if(0b0001 == (instr & 0b1111)) {
        unsigned srcA = (instr & 7168) >> 10;
        unsigned srcB = (instr & 896) >> 7;
        unsigned Dst = (instr & 112) >> 4;
        uint16_t result = regs[srcA] - regs[srcB];
        regs[Dst] = result;
        if(Dst == 0){ regs[Dst] = 0;}
        pc += 1;
        
    
    //run instruction for the  'or' opcode
    }else if (0b0010 == (instr & 0b1111)) {
        unsigned srcA = (instr & 7168) >> 10;
        unsigned srcB = (instr & 896) >> 7;
        unsigned Dst = (instr & 112) >> 4;
        regs[Dst] = regs[srcA] | regs[srcB];
        if(Dst == 0){ regs[Dst] = 0;}
        pc += 1;
    
    //run instruction for the 'and' opcode
    }else if (0b0011 == (instr & 0b1111)) {
        unsigned srcA = (instr & 7168) >> 10;
        unsigned srcB = (instr & 896) >> 7;
        unsigned Dst = (instr & 112) >> 4;
        regs[Dst] = regs[srcA] & regs[srcB];
        if(Dst == 0){ regs[Dst] = 0;}
        pc += 1;
    
    //run instruction for the 'stl' opcode
    }else if (0b0100 == (instr & 0b1111)){
        unsigned srcA = (instr & 7168) >> 10;
        unsigned srcB = (instr & 896) >> 7;
        unsigned Dst = (instr & 112) >> 4;
        if (regs[srcA] < regs[srcB]){
            regs[Dst] = 1;
            if(Dst == 0){ regs[Dst] = 0;}
        }else{
            regs[Dst] = 0;
            if(Dst == 0){ regs[Dst] = 0;}
        }
        pc += 1;
     
    //run instruction for  'jr' opcode
    }else{
        unsigned srcA = (instr & 7168) >> 10;
        pc = regs[srcA];
    }


    

}

/*function excetude intruction for two_reg_instr*/
void two_reg_instr(uint16_t &pc, uint16_t regs[], uint16_t instr,uint16_t memory[]){
   
    //run instruction for the 'addi' opcode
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
        if(srcB == 0){ regs[srcB] = 0;}
        pc += 1;
    //run instruction for the 'stli' opcode
    }else if(0b111 == (instr >> 13)){
        unsigned srcA = (instr & 7168) >> 10;
        unsigned srcB = (instr & 896) >> 7;
        int16_t immediate = (instr & 0b1111111);
        immediate = (immediate & 64) ? (immediate | 65408) : immediate;
        if(regs[srcA] < immediate){
            regs[srcB] = 1;
            if(srcB == 0){ regs[srcB] = 0;}
        }else{
            regs[srcB] = 0;
            if(srcB == 0){ regs[srcB] = 0;}
        }
        pc += 1;
    //run instruction for the 'lw' opcode
    }else if (0b100 == (instr >> 13)) {
        unsigned srcA = (instr & 7168) >> 10;
        unsigned srcB = (instr & 896) >> 7;
        int16_t imm;
        if(0b1000000 == ((instr & 127) & 64)){
            imm = seven_bit_negative((instr & 127));
        }else{
            imm = (instr & 127);
        }
        regs[srcB] = memory[(regs[srcA] + imm) & 8191];
        if(srcB == 0){ regs[srcB] = 0;}
        pc += 1;
    //run instruction for the  'sw' opcode
    } else if (0b101 == (instr >> 13)) {
        unsigned srcA = (instr & 7168) >> 10;
        unsigned srcB = (instr & 896) >> 7;
        int16_t imm;
        if(0b1000000 == ((instr & 127) & 64)){
            imm = seven_bit_negative((instr & 127));
        }else{
            imm = (instr & 127);
        }
        memory[(regs[srcA] + imm) & 8191] = regs[srcB]; 
        pc += 1;
    // run instruction for the 'jeq' opcode
    } else if (0b110 == (instr >> 13)) {
        unsigned srcA = (instr & 7168) >> 10;
        unsigned srcB = (instr & 896) >> 7;
        int16_t imm;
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
void no_reg_instr(bool& halt, uint16_t &pc, uint16_t regs[],uint16_t instr){

    //check if a halt has happened
    unsigned target  = (instr & 8191);
    if(target == pc){
        halt = true;
    }

    //run instruction for the 'j' opcode
    if(0b010 == (instr >> 13)){
        pc = (instr & 8191);
    }else{
        //else runs instruction the 'jal' opcode
        regs[7] = pc + 1;
        pc = (instr & 8191);
    }

    
    
}

/*
    Prints out the correctly-formatted configuration of a cache.

    @param cache_name The name of the cache. "L1" or "L2"

    @param size The total size of the cache, measured in memory cells.
        Excludes metadata

    @param assoc The associativity of the cache. One of [1,2,4,8,16]

    @param blocksize The blocksize of the cache. One of [1,2,4,8,16,32,64])

    @param num_rows The number of rows in the given cache.
*/
void print_cache_config(const string &cache_name, int size, int assoc, int blocksize, int num_rows) {
    cout << "Cache " << cache_name << " has size " << size <<
        ", associativity " << assoc << ", blocksize " << blocksize <<
        ", rows " << num_rows << endl;
}

/*
    Prints out a correctly-formatted log entry.

    @param cache_name The name of the cache where the event
        occurred. "L1" or "L2"

    @param status The kind of cache event. "SW", "HIT", or
        "MISS"

    @param pc The program counter of the memory
        access instruction

    @param addr The memory address being accessed.

    @param row The cache row or set number where the data
        is stored.
*/
void print_log_entry(const string &cache_name, const string &status, int pc, int addr, int row) {
    cout << left << setw(8) << "L" + cache_name + " " + status <<  right <<
        " pc:" << setw(5) << pc <<
        "\taddr:" << setw(5) << addr <<
        "\trow:" << setw(4) << row << endl;
}

void create_cache(vector<vector<vector<Block>>> &cache, vector<int> &num_rows){
    
    //create cache
    for(size_t j = 0; j < num_rows.size(); j++){
        vector<vector<Block>> level(num_rows[j]);
        cache.push_back(level);
    }           
}

//This function is used for handleling Misses with evition  and the LRU protocol
void LRU_protocol(Cache &cache, int level, int row, Block &block){
    //index to know which block to replace
    size_t index_to_replace; 
    //check if the cahce is direct mapped -> which mean the time  of the block it not taken into account
    if(cache.associativity[level] == 1){
        cache.data[level][row][0] = block;
    //check which block has the been in the row the longest by checking which one was added in the earliest cycle
    }else if(cache.data[level][row].size() != cache.associativity[level]){
        cache.data[level][row].push_back(block);
    }else{
    
         index_to_replace = 0;
    
        for(size_t i = 0; i < (cache.data[level][row].size()); i++){

            if(cache.data[level][row][i].LRU < cache.data[level][row][index_to_replace].LRU){
                index_to_replace = i;
        
            }

            
        }

        cache.data[level][row][index_to_replace] = block;
    }
    
    
}


void cache_request(Cache &cache, int address, uint16_t instruction, int LRUcounter, int pc){

    string status;

    if(instruction == 0b101){
        //If write request
        for(size_t i = 0; i < cache.data.size(); i++){
            // create a block for the address that goes into that level of cache
            Block block;
            int blockid = address / cache.blocksize[i];
            // find the row
            int row = blockid % cache.rows[i];
            //find the tag
            int tag = blockid / cache.rows[i];
            //mark that block with the tag
            block.tag = tag;
            //add the LRU to the block
            block.LRU = LRUcounter;
            //if the row is full the call the LRU policy
            if(cache.data[i][row].size() == cache.associativity[i]){
               // call the LRU policy function
               LRU_protocol(cache, i, row, block);
            }else{
                //if there space in the row then just add the block
                cache.data[i][row].push_back(block);
            }
            status = "SW";
            print_log_entry(to_string(i+1), status, pc, address, row);
        
        }
        
    }else{
        //If Read request
        status = "MISS";
        for(size_t i=0; i < cache.data.size(); i++){
                int blockid = address / cache.blocksize[i];
                // find the row 
                int row = blockid % cache.rows[i];
                // find the tag
                int tag = blockid / cache.rows[i];

            if(status == "HIT"){
                break;
            }
            
            for(size_t j=0; j < cache.data[i][row].size(); j++){

                
                if(cache.data[i][row].size() != 0 and cache.data[i][row][j].tag == tag){
                   
                    //hit
                    status = "HIT";
                    // write to the log
                    print_log_entry(to_string(i+1), status, pc, address, row);
                    //update the LRU
                    cache.data[i][row][j].LRU = LRUcounter;
                    break;
                }
        
         
            }
            if(status == "MISS"){
                // create a block for the address that goes into that level of cache
                Block block;
                block.tag = tag;
                block.LRU = LRUcounter;
                //add the LRU;
                if(cache.data[i][row].size() == 0){
                    //miss because the row is empty
                    status = "MISS";
                    // write log for that level
                    print_log_entry(to_string(i+1), status, pc, address, row);
                    //add block to that level
                    cache.data[i][row].push_back(block);
                }else{
                    // miss with envition
                    status = "MISS";
                    //call the LRU function
                    LRU_protocol(cache, i, row, block);
                    //write log for that level
                    print_log_entry(to_string(i+1), status, pc, address, row);
                    
                        
                            
                }
            }
            
            
            
        }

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
    string cache_config;
    for (int i=1; i<argc; i++) {
        string arg(argv[i]);
        if (arg.rfind("-",0)==0) {
            if (arg== "-h" || arg == "--help")
                do_help = true;
            else if (arg=="--cache") {
                i++;
                if (i>=argc)
                    arg_error = true;
                else
                    cache_config = argv[i];
            }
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
        cerr << "usage " << argv[0] << " [-h] [--cache CACHE] filename" << endl << endl;
        cerr << "Simulate E20 cache" << endl << endl;
        cerr << "positional arguments:" << endl;
        cerr << "  filename    The file containing machine code, typically with .bin suffix" << endl<<endl;
        cerr << "optional arguments:"<<endl;
        cerr << "  -h, --help  show this help message and exit"<<endl;
        cerr << "  --cache CACHE  Cache configuration: size,associativity,blocksize (for one"<<endl;
        cerr << "                 cache) or"<<endl;
        cerr << "                 size,associativity,blocksize,size,associativity,blocksize"<<endl;
        cerr << "                 (for two caches)"<<endl;
        return 1;
    }

    /* parse cache config */
    if (cache_config.size() > 0) {
        vector<int> parts;
        size_t pos;
        size_t lastpos = 0;
        while ((pos = cache_config.find(",", lastpos)) != string::npos) {
            parts.push_back(stoi(cache_config.substr(lastpos,pos)));
            lastpos = pos + 1;
        }
        parts.push_back(stoi(cache_config.substr(lastpos)));
        if (parts.size() == 3) {
            int L1size = parts[0];
            int L1assoc = parts[1];
            int L1blocksize = parts[2];

            // TODO: execute E20 program and simulate one cache here
            

            //print the cache configuration
            print_cache_config("L1", L1size, L1assoc, L1blocksize, L1size/(L1assoc*L1blocksize));
            

            Cache cache;
            cache.rows = {L1size/(L1assoc*L1blocksize)};
            cache.blocksize = {L1blocksize};
            cache.associativity = {L1assoc};
            //create the cache
            create_cache(cache.data,cache.rows);


            ifstream f(filename);
            if (!f.is_open()) {
                cerr << "Can't open file "<<filename<<endl;
                return 1;
            }

            // TODO: your code here. Load f and parse using load_machine_code
            
            uint16_t memory[MEM_SIZE] = {0};
            load_machine_code(f, memory);

            // TODO: your code here. Do simulation.

            //initialized variable
            uint16_t  instr;
            uint16_t opcode;
            uint16_t reg[NUM_REGS] = {0};
            uint16_t pc = 0;
            int LRUcounter = 0;

            //run through the instructions
            bool halt = false;
            while(halt == false){
                instr = memory[pc];
                opcode = (instr >> 13);
                LRUcounter++;
                if (opcode == 0b000){
                    three_reg_instr(pc,reg,instr);
                } else if(opcode == 0b111 || opcode == 0b100|| opcode == 0b101|| opcode == 0b110|| opcode == 0b001){
                    
                    uint16_t immediate = (instr & 0b1111111);
                    immediate = (immediate & 64) ? (immediate | 65408) : immediate;
                    int address = reg[(instr & 7168) >> 10] + immediate;
                    //run the request for read and write instructions
                    if(opcode == 0b100 || opcode == 0b101){
                        cache_request(cache, address, opcode, LRUcounter, pc);
                    }
                    two_reg_instr(pc,reg, instr, memory);
                   
                }else if(opcode == 0b010 || opcode == 0b011){
                    no_reg_instr(halt,pc,reg, instr);
                }else{
                    pc++;
                }
                
            }

            // TODO: your code here. print the final state of the simulator before ending, using print_state

            //size_t const static new_mem = 1<<7;

            //print_state(pc, reg, memory, new_mem);
            
        
                
        } else if (parts.size() == 6) {
            int L1size = parts[0];
            int L1assoc = parts[1];
            int L1blocksize = parts[2];
            int L2size = parts[3];
            int L2assoc = parts[4];
            int L2blocksize = parts[5];
            // TODO: execute E20 program and simulate two caches here
            print_cache_config("L1", L1size, L1assoc, L1blocksize, L1size/(L1assoc*L1blocksize));
            print_cache_config("L2", L2size, L2assoc, L2blocksize, L2size/(L2assoc*L2blocksize));
                
            Cache cache; 
            cache.rows = {L1size/(L1assoc*L1blocksize),L2size/(L2assoc*L2blocksize) };
            cache.blocksize = {L1blocksize,L2blocksize};
            cache.associativity = {L1assoc,L2assoc};
            //create the cache structure
            create_cache(cache.data, cache.rows);



            ifstream f(filename);
            if (!f.is_open()) {
                cerr << "Can't open file "<<filename<<endl;
                return 1;
            }

            // TODO: your code here. Load f and parse using load_machine_code
            
            uint16_t memory[MEM_SIZE] = {0};
            load_machine_code(f, memory);

            // TODO: your code here. Do simulation.

            //initialized variable
            uint16_t  instr;
            uint16_t opcode;
            uint16_t reg[NUM_REGS] = {0};
            uint16_t pc = 0;
            int LRUcounter = 0;

            //run through the instructions
            bool halt = false;
            while(halt == false){
                instr = memory[pc & 8191];
                opcode = (instr >> 13);
                if (opcode == 0b000){
                    three_reg_instr(pc,reg,instr);
                } else if(opcode == 0b111 || opcode == 0b100|| opcode == 0b101|| opcode == 0b110|| opcode == 0b001){
                    int16_t immediate = (instr & 0b1111111);
                    immediate = (immediate & 64) ? (immediate | 65408) : immediate;
                    int address = (reg[(instr & 7168) >> 10] + immediate) & 8191;
                    if(opcode == 0b100 || opcode == 0b101){
                        LRUcounter++;
                        // run the cache request 
                        cache_request(cache, address, opcode, LRUcounter, pc);
                    }
                    two_reg_instr(pc,reg, instr, memory);
                }else if(opcode == 0b010 || opcode == 0b011){
                    no_reg_instr(halt,pc,reg, instr);
                }else{
                    pc++;
                }
                
            }

            // TODO: your code here. print the final state of the simulator before ending, using print_state

            //size_t const static new_mem = 1<<7;

            //print_state(pc, reg, memory, new_mem);
            

        } else {
            cerr << "Invalid cache config"  << endl;
            return 1;
        }
    }

    return 0;
}
//ra0Eequ6ucie6Jei0koh6phishohm9
