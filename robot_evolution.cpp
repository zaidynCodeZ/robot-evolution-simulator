//Final Project

#include <iostream>
#include <iomanip>
#include <string>
#include <cstdlib>
#include <ctime>
using namespace std;


//Simulation Variables
//Trials
const int TRIALS = 10000; // How many generations to run
const int ROBOT_COUNT = 100;
const bool PLAY_BEST_ROBOT = false; // If true, will simulate the best robot of the final generation

//Map
const int MAP_ROWS = 10;
const int MAP_COLS = 10;
const int BATTERY_RATE = 40; // % of cells filled with batteries

//Robot
const int MUTATION_RATE = 5; // % chance of mutation during reproduction
const int GENE_COUNT = 16; // Number of genes per robot
const int STARTING_ENERGY = 5; // Starting energy for each robot
const int BATTERY_ENERGY = 5; // Energy gained per battery collected


//Singleton Random Number Generator from Assignment 1
class RandomNumberGenerator {
private:
    //Defines the single instance for all objects of this class
    static RandomNumberGenerator* instance;
    //Constructor based on current time seed
    RandomNumberGenerator() { srand(static_cast<unsigned int>(time(0))); }
public:
    //Static method to get the single instance of the class
    //If instance does not exist, create it
    static RandomNumberGenerator* getInstance() {
        if (!instance) {
            instance = new RandomNumberGenerator();
        }
        return instance;
    }
    //Method to get a random integer between 1 and 100
    int getRandom() {
        return rand() % 100 + 1;
    }
};
//Define the static instance pointer
RandomNumberGenerator* RandomNumberGenerator::instance = nullptr;


//The map the robot navigates
class Map 
{
    public:
        int map[MAP_ROWS][MAP_COLS];

        //Constructor
        Map() {
            //Get RNG instance
            RandomNumberGenerator* rng = RandomNumberGenerator::getInstance();

            //Calculate number of batteries to place
            int batteryCount = MAP_ROWS * MAP_COLS * BATTERY_RATE / 100;
            //Initialize map with walls and empty spaces
            //1 = Wall, 0 = Empty
            for (int i = 0; i < MAP_ROWS; i++) {
                for (int j = 0; j < MAP_COLS; j++) {
                    if (i == 0 || i == MAP_ROWS - 1 || j == 0 || j == MAP_COLS - 1) {
                        map[i][j] = 1; // Wall
                    } else {
                        map[i][j] = 0; // Empty space
                    }
                }
            }

            //Loop to populate batteries; Equal to BATTERY_RATE % of map
            //Walls cannot have batteries and only 1 battery per cell
            //2 = Battery
            while (batteryCount > 0) {
                int r = rng->getRandom() % (MAP_ROWS - 2) + 1;
                int c = rng->getRandom() % (MAP_COLS - 2) + 1;
                if (map[r][c] == 0) {
                    map[r][c] = 2; // Battery
                    batteryCount--;
                }
            }
        }

        //Clear a cell (used when robot collects a battery)
        void empty(int x, int y) {
            map[x][y] = 0;
        }

        //Sense surrounding cells; returns a 4-digit integer representing the contents of adjacent cells
        int sense(int x, int y) {
            int out = map[x - 1][y] * 1000; // North
            out += map[x][y + 1] * 100; // East
            out += map[x + 1][y] * 10; // South
            out += map[x][y - 1]; // West

            return out;
        }
};


struct Gene
{
    private: 
        //Every gene has a sensor code and a movement direction
        //If sensor code matches what robot sees, robot moves in the gene's direction
        int code;
        int direction;

    public:
        //Default constructor
        Gene() : code(0), direction(0) {}

        //Parameterized constructor
        //c = sensor code, a = action/direction
        Gene(int c, int a) : code(c), direction(a) {}

        //Check if gene matches sensor input
        bool match(int sensor) {
            return code == sensor;
        }

        //Get movement direction
        int dir() {
            return direction;
        }

        //For testing
        void printGenes() {
            cout << "Gene Code: " << code << " Direction: ";
            switch (this->direction) {
                case 0:
                     cout << "North" << endl;
                    break;
                case 1:
                    cout << "East" << endl;
                    break;
                case 2:
                    cout << "South" << endl;
                    break;
                case 3:
                    cout << "West" << endl;
                    break;
            }
        }
};


//Function prototype for new random gene code
int newGeneCode();

class Robot 
{
    private:
        Map map;
        int x, y;
        int lifetime;
        int energy = STARTING_ENERGY;

        Gene genes[GENE_COUNT];

    public:
        //Default constructor
        Robot() : lifetime(0) {
            //Every robot gets its own map
            map = Map();

            RandomNumberGenerator* rng = RandomNumberGenerator::getInstance();
            //Robot starting coords
            x = rng->getRandom() % (MAP_ROWS - 2) + 1;
            y = rng->getRandom() % (MAP_COLS - 2) + 1;
            //Make sure robot lands on an empty square
            while (map.map[x][y] != 0) {
                x = rng->getRandom() % (MAP_ROWS - 2) + 1;
                y = rng->getRandom() % (MAP_COLS - 2) + 1;
            }

            //Generating random genes
            for (int i = 0; i < GENE_COUNT; i++) {
                //Gene code
                int gene = newGeneCode();

                //Make sure gene code is unique before establishing
                bool unique = false;
                while (!unique) {
                    unique = true;
                    for (int j = 0; j < i; j++) {
                        if (genes[j].match(gene)) {
                            unique = false;
                            gene = newGeneCode();
                            break;
                        }
                    }
                }
                //Movement Direction
                int action = rng->getRandom() % 4;

                genes[i] = Gene(gene, action);
            }
        }

        //Constructor for child robots that inherit genes from parents
        //First half come from mom, second half from pop
        //Chance of mutation that generates a random gene
        Robot(Robot& mom, Robot& pop) : lifetime(0) {
            map = Map();

            RandomNumberGenerator* rng = RandomNumberGenerator::getInstance();
            //Robot starting coords
            x = rng->getRandom() % (MAP_ROWS - 2) + 1;
            y = rng->getRandom() % (MAP_COLS - 2) + 1;
            //Drop robot on an empty square
            while (map.map[x][y] != 0) {
                x = rng->getRandom() % (MAP_ROWS - 2) + 1;
                y = rng->getRandom() % (MAP_COLS - 2) + 1;
            }

            //Establishing genes based on mother and father with chance of mutation
            for (int i = 0; i < GENE_COUNT; i++) {
                if (rng->getRandom() <= MUTATION_RATE) {
                    //Mutation: random gene created
                    int gene = newGeneCode();

                    //Make sure gene code is unique before establishing
                    bool unique = false;
                    while (!unique) {
                        unique = true;
                        for (int j = 0; j < i; j++) {
                            if (genes[j].match(gene)) {
                                unique = false;
                                gene = newGeneCode();
                                break;
                            }
                        }
                    }

                    //Movement Direction
                    int action = rng->getRandom() % 4;

                    genes[i] = Gene(gene, action);
                } else if (i < GENE_COUNT / 2) {
                    //First half from mom
                    genes[i] = mom.getGenes()[i];
                } else {
                    //Second half from pop
                    genes[i] = pop.getGenes()[i];
                }
            }
        }

        //Move robot based on genetics and map sensing
        //Checks every gene for an exact match to sensor input
        //If gene is a match or if the gene is the caboose, robot moves in the gene's direction
        //Every move costs 1 energy; landing on a battery square restores energy and 
        //consumes the battery
        void move() {
            //Get sensor input
            int sensor = map.sense(x, y);

            //Check genes for matching sensor code
            for (int i = 0; i < GENE_COUNT; i++) {
                //Check if the gene is matching or if it's the default gene
                if (genes[i].match(sensor) || i == GENE_COUNT - 1) {
                    //Execute action based on genetic code; Cannot move into walls
                    switch (genes[i].dir()) {
                        case 0: // Move North
                            if (map.map[x - 1][y] != 1) {
                                x--;
                            }
                            break;
                        case 1: // Move East
                            if (map.map[x][y + 1] != 1) {
                                y++;
                            }
                            break;
                        case 2: // Move South
                            if (map.map[x + 1][y] != 1) {
                                x++;
                            }
                            break;
                        case 3: // Move West
                            if (map.map[x][y - 1] != 1) {
                                y--;
                            }
                            break;
                    }
                    break;
                }
            }
            //Lose energy per move
            energy--;

            //Track movecount
            lifetime++;

            //Collect batttery if present
            if (map.map[x][y] == 2) {
                energy += BATTERY_ENERGY;
                map.empty(x, y);
            }
        }

        //Get # of turns survived
        int getLifetime() {
            return lifetime;
        }

        //Checks if energy is above 0
        bool isAlive() {
            return energy > 0;
        }

        //Reset robot for next generation
        void reset() {
            //Starting conditions
            energy = STARTING_ENERGY;
            lifetime = 0;
            map = Map();

            RandomNumberGenerator* rng = RandomNumberGenerator::getInstance();
            //Robot starting coords
            x = rng->getRandom() % (MAP_ROWS - 2) + 1;
            y = rng->getRandom() % (MAP_COLS - 2) + 1;
            //Drop robot on an empty square
            while (map.map[x][y] != 0) {
                x = rng->getRandom() % (MAP_ROWS - 2) + 1;
                y = rng->getRandom() % (MAP_COLS - 2) + 1;
            }
        }

        Gene* getGenes() {
            return genes;
        }
        
        //For testing; Prints robot's map with robot position
        void mapPrint() {
            for (int i = 0; i < MAP_ROWS; i++) {
                for (int j = 0; j < MAP_COLS; j++) {
                    if (i == x && j == y) {
                        cout << "R";
                    } else {
                        cout << map.map[i][j];
                    }
                }
                cout << endl;
            }
        }

        //For testing; Prints robot's sensor information
        int sees() {
            return map.sense(x, y);
        }

        //For testing; Prints robot's current energy
        int getEnergy() {
            return energy;
        }

        //For testing; Prints robot's genes
        void genePrint() {
            for (int i = 0; i < GENE_COUNT; i++) {
                genes[i].printGenes();
            }
        }
};


//Function Prototypes
void radixSort(Robot* bots[], int size);
void runTrials(int robotNum, int trials);
void watchRobotPlay(Robot* bot);


int main() {
    runTrials(ROBOT_COUNT, TRIALS);

    return 0;
}


//Radix sort robot lifetimes
void radixSort(Robot* bots[], int size) {
    //Get longest lifetime from generation
    int maxLifetime = 0;
    for (int i = 0; i < size; i++) {
        if (bots[i]->getLifetime() > maxLifetime) {
            maxLifetime = bots[i]->getLifetime();
        }
    }

    //Radix sort based on lifetime

    //Radix sort arranges based on each digit
    //Bucket sorts 1s place, then 10s place, then 100s place, etc.
    for (int exp = 1; maxLifetime / exp > 0; exp *= 10) {
        //New output array
        Robot** output = new Robot*[size];

        //Building counter of each digit
        int count[10] = {0};
        for (int i = 0; i < size; i++) {
            count[(bots[i]->getLifetime() / exp) % 10]++;
        }

        //Getting indices based on # of each digit
        for (int i = 1; i < 10; i++) {
            count[i] += count[i - 1];
        }

        //Placing robots in output array based on indice of exp digit
        for (int i = size - 1; i >= 0; i--) {
            output[count[(bots[i]->getLifetime() / exp) % 10] - 1] = bots[i];
            count[(bots[i]->getLifetime() / exp) % 10]--;
        }

        //Copy sorted output back to original array
        for (int i = 0; i < size; i++) {
            bots[i] = output[i];
        }

        delete[] output;
    }
}

//Generates a new random gene code (4-digit integer with digits 0-2)
//Matches the format of the sensor input
int newGeneCode() {
    RandomNumberGenerator* rng = RandomNumberGenerator::getInstance();
    int gene = 0;
    gene += rng->getRandom() % 3 * 1000;
    gene += rng->getRandom() % 3 * 100;
    gene += rng->getRandom() % 3 * 10;
    gene += rng->getRandom() % 3 * 1;

    return gene;
}

//Runs the genetic algorithm trials
void runTrials(int robotNum, int trials) {
    //Gen #
    int generation = 1;

    //Print every # trials
    int period = trials / 5;

    //Performance trackers
    int bestLifetime = 0;
    int lifeGen = 0;
    int bestAvg = 0;
    int avgGen = 0;

    //Creates array of robots with random genes
    Robot** bots = new Robot*[robotNum];
    for (int i = 0; i < robotNum; i++) {
        bots[i] = new Robot();
    }

    //Run trials
    for (int trial = 0; trial < trials; trial++) {
        //Simulate each robot until death and track lifetimes
        int lifetimeSum = 0;
        for (int i = 0; i < robotNum; i++) {
            while (bots[i]->isAlive()) {
                bots[i]->move();
            }
            lifetimeSum += bots[i]->getLifetime();
        }
        //Sort robots by lifetime to find the best performers
        radixSort(bots, robotNum);
        if (generation == 1 || generation % period == 0) {
            cout << "| Generation " << setw(6) << generation << 
            " | Average Lifetime: " << setw(5) << lifetimeSum / robotNum << 
            " | Longest Lifetime: " << setw(6) << bots[robotNum - 1]->getLifetime() << 
            " |" << endl;
        }
        
        //Update best performers if needed
        if (bots[robotNum - 1]->getLifetime() > bestLifetime) {
            bestLifetime = bots[robotNum - 1]->getLifetime();
            lifeGen = generation;
        }

        if (lifetimeSum / robotNum > bestAvg) {
            bestAvg = lifetimeSum / robotNum;
            avgGen = generation;
        }

        generation++;

        //If this is not the last generation in the trial, reproduce to get next generation
        if (trial < trials - 1) {
            //Return robots to starting conditions
            for (int i = 0; i < robotNum; i++) {
                //For testing: Display every robot lifetime
                //cout << "Robot " << i + 1 << " lifetime: " << bots[i]->getLifetime() << endl;
                bots[i]->reset();
            }
            
            //Replace weakest 50% of robots with children of the top 50%
            //Each pair of parents produces 2 children
            //Strongest reproduces with 2nd strongest, 3rd with 4th, etc.
            for (int i = 0; i + 1 < robotNum / 2; i += 2) {
                delete bots[i];
                delete bots[i + 1];
                //First child gets first half of mom's genes, second half of pop's genes
                bots[i] = new Robot(*bots[robotNum - i - 1], *bots[robotNum - i - 2]);
                //Second child gets first half of pop's genes, second half of mom's genes
                bots[i + 1] = new Robot(*bots[robotNum - i - 2], *bots[robotNum - i - 1]);
            }
        }
    }

    //Display best performers
    cout << endl;
    cout << "Longest lifetime achieved: " << bestLifetime << " in generation " << lifeGen << "." << endl;
    cout << "Highest average lifetime achieved: " << bestAvg << " in generation " << avgGen << "." << endl << endl;

    //If enabled, watch the best robot of the final generation play
    if (PLAY_BEST_ROBOT) {
        cout << "Watching the best robot of the final generation play:" << endl << endl;
        radixSort(bots, robotNum);
        bots[robotNum - 1]->genePrint();
        cout << endl;
        watchRobotPlay(bots[robotNum - 1]);
    }
    
    //Clean up robot pointers
    for (int i = 0; i < robotNum; i++) {
        delete bots[i];
    }
    delete[] bots;
}

void watchRobotPlay(Robot* bot) {
    //Reset robot to starting conditions
    bot->reset(); 

    //Display the most optimized robot's genes
    bot->genePrint();

    while (bot->isAlive()) {
        //Display robot's map, sensor input, chosen move, energy, and lifetime until it dies
        bot->mapPrint();
        cout << "Bot sees: " << bot->sees() << endl;
        for (int i = 0; i < GENE_COUNT; i++) {
            if (bot->getGenes()[i].match(bot->sees()) || i == GENE_COUNT - 1) {
                cout << "Bot moves: ";
                switch (bot->getGenes()[i].dir()) {
                    case 0:
                        cout << "North";
                        break;
                    case 1:
                        cout << "East";
                        break;
                    case 2:
                        cout << "South";
                        break;
                    case 3:
                        cout << "West";
                        break;
                }
                cout << " based on gene " << i + 1 << endl << endl;
                break;
            }
        }

        cout << "Bot energy: " << bot->getEnergy() << endl;
        cout << "Bot Lifetime: " << bot->getLifetime() << " moves." << endl;
        cout << "----------------------------------------" << endl;

        bot->move();
    }
}
