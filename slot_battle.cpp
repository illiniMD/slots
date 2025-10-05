#include <iostream>
#include <vector>
#include <string>
#include <random>
#include <ctime>
#include <algorithm>

class SlotMachine {
public:
    std::string name;
    int health;
    int x, y;
    std::vector<std::string> symbols = {"Cherry", "Lemon", "Orange", "Plum", "Bell", "Bar", "7"};

    SlotMachine(const std::string& n, int h = 100, int px = 0, int py = 0) : name(n), health(h), x(px), y(py) {}

    std::vector<std::string> spin() {
        std::vector<std::string> reels(3);
        std::random_device rd;
        std::mt19937 gen(rd());
        std::uniform_int_distribution<> dis(0, symbols.size() - 1);
        for (int i = 0; i < 3; ++i) {
            reels[i] = symbols[dis(gen)];
        }
        return reels;
    }

    int evaluate_spin(const std::vector<std::string>& reels) {
        std::set<std::string> unique(reels.begin(), reels.end());
        if (unique.size() == 1) return 50;  // Three of a kind
        if (unique.size() == 2) return 20;  // Two of a kind
        return 5;  // All different
    }

    void display_spin(const std::vector<std::string>& reels) {
        std::cout << "  " << reels[0] << " | " << reels[1] << " | " << reels[2] << "  " << std::endl;
    }
};

bool battle(SlotMachine& attacker, SlotMachine& defender) {
    std::cout << "\nBattle: " << attacker.name << " vs " << defender.name << std::endl;
    while (attacker.health > 0 && defender.health > 0) {
        // Attacker turn
        std::cout << "\n" << attacker.name << "'s spin:" << std::endl;
        auto reels = attacker.spin();
        attacker.display_spin(reels);
        int damage = attacker.evaluate_spin(reels);
        std::cout << "Damage dealt: " << damage << std::endl;
        defender.health -= damage;
        std::cout << defender.name << "'s health: " << defender.health << std::endl;

        if (defender.health <= 0) {
            std::cout << "\n" << attacker.name << " defeats " << defender.name << "!" << std::endl;
            return true;  // Attacker wins
        }

        // Defender turn
        std::cout << "\n" << defender.name << "'s spin:" << std::endl;
        reels = defender.spin();
        defender.display_spin(reels);
        damage = defender.evaluate_spin(reels);
        std::cout << "Damage dealt: " << damage << std::endl;
        attacker.health -= damage;
        std::cout << attacker.name << "'s health: " << attacker.health << std::endl;

        if (attacker.health <= 0) {
            std::cout << "\n" << defender.name << " defeats " << attacker.name << "!" << std::endl;
            return false;  // Defender wins
        }
    }
    return attacker.health > 0;
}

class RoguelikeSlotBattle {
private:
    int width, height, num_enemies;
    SlotMachine player;
    std::vector<SlotMachine> enemies;
    std::vector<std::vector<char>> map_grid;

    void generate_level() {
        // Create open map with random walls
        map_grid = std::vector<std::vector<char>>(height, std::vector<char>(width, '.'));
        
        // Add random walls (20% density)
        std::random_device rd;
        std::mt19937 gen(rd());
        std::uniform_int_distribution<> wall_dis(0, width * height - 1);
        int num_walls = static_cast<int>(width * height * 0.2);
        for (int i = 0; i < num_walls; ++i) {
            while (true) {
                int idx = wall_dis(gen);
                int wx = idx % width;
                int wy = idx / width;
                if (map_grid[wy][wx] == '.') {
                    map_grid[wy][wx] = '#';
                    break;
                }
            }
        }
        
        // Place player on floor
        std::uniform_int_distribution<> pos_dis(0, width * height - 1);
        while (true) {
            int idx = pos_dis(gen);
            int px = idx % width;
            int py = idx / width;
            if (map_grid[py][px] == '.') {
                player.x = px;
                player.y = py;
                break;
            }
        }
        
        // Place enemies on floor, not on player
        enemies.clear();
        for (int i = 0; i < num_enemies; ++i) {
            while (true) {
                int idx = pos_dis(gen);
                int ex = idx % width;
                int ey = idx / width;
                if (map_grid[ey][ex] == '.' && 
                    (ex != player.x || ey != player.y) &&
                    std::find_if(enemies.begin(), enemies.end(), [&](const SlotMachine& e) { return e.x == ex && e.y == ey; }) == enemies.end()) {
                    enemies.emplace_back("Enemy" + std::to_string(i + 1), 80, ex, ey);
                    break;
                }
            }
        }
    }

    void display() {
        for (int y = 0; y < height; ++y) {
            for (int x = 0; x < width; ++x) {
                if (x == player.x && y == player.y) {
                    std::cout << '@';
                } else if (std::find_if(enemies.begin(), enemies.end(), [&](const SlotMachine& e) { 
                    return e.x == x && e.y == y && e.health > 0; 
                }) != enemies.end()) {
                    std::cout << 'E';
                } else {
                    std::cout << map_grid[y][x];
                }
            }
            std::cout << std::endl;
        }
        std::cout << "\nPlayer health: " << player.health << " | Enemies left: " << 
            std::count_if(enemies.begin(), enemies.end(), [](const SlotMachine& e) { return e.health > 0; }) << std::endl;
    }

    bool move_entity(SlotMachine& entity, int dx, int dy) {
        int nx = entity.x + dx;
        int ny = entity.y + dy;
        if (nx >= 0 && nx < width && ny >= 0 && ny < height && 
            map_grid[ny][nx] != '#' && 
            (nx != player.x || ny != player.y || &entity == &player)) {
            entity.x = nx;
            entity.y = ny;
            return true;
        }
        return false;
    }

    void move_enemies() {
        std::random_device rd;
        std::mt19937 gen(rd());
        std::vector<std::pair<int, int>> directions = {{-1, 0}, {1, 0}, {0, -1}, {0, 1}, {0, 0}};
        for (auto& enemy : enemies) {
            if (enemy.health > 0) {
                auto [dx, dy] = directions[std::uniform_int_distribution<>(0, 4)(gen)];
                move_entity(enemy, dx, dy);
            }
        }
    }

    bool check_collisions() {
        for (auto& enemy : enemies) {
            if (enemy.health > 0 && enemy.x == player.x && enemy.y == player.y) {
                std::cout << "\nCollision! Battle starts!" << std::endl;
                bool player_wins = battle(player, enemy);
                if (!player_wins) {
                    return true;  // Player lost
                } else {
                    enemy.health = 0;  // Mark as defeated
                }
            }
        }
        return false;  // No loss
    }

public:
    RoguelikeSlotBattle(int w = 20, int h = 15, int ne = 3) : width(w), height(h), num_enemies(ne), player("Player", 100) {
        generate_level();
        std::cout << "Welcome to Roguelike Slot Machine Battle!" << std::endl;
        std::cout << "Explore the grid, battle enemies by moving into them." << std::endl;
        std::cout << "w/a/s/d to move, q to quit." << std::endl;
        std::cout << "Permadeath: lose all health and game over." << std::endl << std::endl;
    }

    void run() {
        char cmd;
        while (player.health > 0) {
            display();
            
            if (std::count_if(enemies.begin(), enemies.end(), [](const SlotMachine& e) { return e.health > 0; }) == 0) {
                std::cout << "\nAll enemies defeated! You win the level!" << std::endl;
                break;
            }
            
            std::cout << "\nMove (w/a/s/d), q=quit: ";
            std::cin >> cmd;
            if (cmd == 'q' || cmd == 'Q') {
                std::cout << "Quit game." << std::endl;
                break;
            }
            
            int dx = 0, dy = 0;
            if (cmd == 'w' || cmd == 'W') dy = -1;
            else if (cmd == 's' || cmd == 'S') dy = 1;
            else if (cmd == 'a' || cmd == 'A') dx = -1;
            else if (cmd == 'd' || cmd == 'D') dx = 1;
            else {
                std::cout << "Invalid command." << std::endl;
                continue;
            }
            
            if (move_entity(player, dx, dy)) {
                if (check_collisions()) break;
                move_enemies();
                if (check_collisions()) break;
            } else {
                std::cout << "Cannot move there (wall or out of bounds)." << std::endl;
            }
        }
        
        if (player.health <= 0) {
            std::cout << "\nGame Over! Permadeath." << std::endl;
        } else {
            std::cout << "\nThanks for playing!" << std::endl;
        }
    }
};

int main() {
    srand(static_cast<unsigned>(time(nullptr)));  // For older random if needed
    RoguelikeSlotBattle game;
    game.run();
    return 0;
}
Add slot battle game
