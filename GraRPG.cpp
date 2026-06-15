#include <iostream>
#include <string>
#include <vector>
#include <memory>
#include <fstream>
#include <stdexcept>
#include <random>
#include <filesystem>

using namespace std;
using namespace filesystem;

// Character counter

class CharacterCounter {
    inline static int count = 0;
public:
    static void increment() { ++count; }
    static int getCount() { return count; }
};


// Attackable interface

class IAttackable {
public:
    virtual void takeDamage(int dmg) = 0;
    virtual bool isAlive() const = 0;
    virtual ~IAttackable() = default;
};


// Base Character class

class Character : public IAttackable {
protected:
    string name;
    int hp;
    int attackPower;

    int energy = 100;
    int maxEnergy = 100;

public:
    Character(const string& n, int h, int a)
        : name(n), hp(h), attackPower(a) {
        CharacterCounter::increment();
    }

    Character(const string& n)
        : Character(n, 100, 10) {
    }

    virtual ~Character() {}

    virtual void attack(IAttackable& target) = 0;
    virtual void specialAttack(IAttackable& target) = 0;

    void takeDamage(int dmg) override {
        hp -= dmg;
        if (hp < 0) hp = 0;
    }

    bool isAlive() const override {
        return hp > 0;
    }

    string getName() const { return name; }
    int getHP() const { return hp; }
    int getAttackPower() const { return attackPower; }
    int getEnergy() const { return energy; }

    bool hasEnergy(int cost) const {
        return energy >= cost;
    }

    void consumeEnergy(int cost) {
        energy -= cost;
        if (energy < 0) energy = 0;
    }

    void restoreEnergy(int amount) {
        energy += amount;
        if (energy > maxEnergy) energy = maxEnergy;
    }

    void setHP(int h) { hp = h; }
    void setAttackPower(int a) { attackPower = a; }
    void setEnergy(int e) {
        energy = e;
        if (energy > maxEnergy) energy = maxEnergy;
        if (energy < 0) energy = 0;
    }
};


// Warrior

class Warrior : public Character {
public:
    Warrior(const string& n)
        : Character(n, 120, 15) {
    }

    void attack(IAttackable& target) override {
        int dmg = attackPower;
        cout << name << " uderza mieczem za " << dmg << " obrazen!\n";
        target.takeDamage(dmg);
    }

    void specialAttack(IAttackable& target) override {
        const int cost = 30;

        if (!hasEnergy(cost)) {
            cout << name << " nie ma energii!\n";
            return;
        }

        consumeEnergy(cost);

        int dmg = attackPower * 2;
        cout << name << " wykonuje MOCNY CIOS za " << dmg
            << " obrazen! (koszt: " << cost << " energii)\n";
        target.takeDamage(dmg);
    }
};


// Mage

class Mage : public Character {
public:
    Mage(const string& n)
        : Character(n, 80, 25) {
    }

    void attack(IAttackable& target) override {
        int dmg = attackPower;
        cout << name << " rzuca zaklecie za " << dmg << " obrazen!\n";
        target.takeDamage(dmg);
    }

    void specialAttack(IAttackable& target) override {
        const int cost = 40;

        if (!hasEnergy(cost)) {
            cout << name << " nie ma many!\n";
            return;
        }

        consumeEnergy(cost);

        int dmg = attackPower * 3;
        cout << name << " rzuca KULE OGNIA za " << dmg
            << " obrazen! (koszt: " << cost << " many)\n";
        target.takeDamage(dmg);
    }
};


// Monster

class Monster : public Character {
public:
    Monster(const string& n, int h, int a)
        : Character(n, h, a) {
    }

    void attack(IAttackable& target) override {
        int dmg = attackPower;
        cout << name << " gryzie za " << dmg << " obrazen!\n";
        target.takeDamage(dmg);
    }

    void specialAttack(IAttackable& target) override {
        attack(target);
    }
};


// Repository

template<typename T>
class Repository {
    vector<shared_ptr<T>> items;
public:
    void add(const shared_ptr<T>& item) {
        items.push_back(item);
    }

    vector<shared_ptr<T>>& getAll() {
        return items;
    }

    shared_ptr<T> getRandom() {
        if (items.empty()) return nullptr;

        static random_device rd;
        static mt19937 gen(rd());
        uniform_int_distribution<> dist(0, items.size() - 1);

        return items[dist(gen)];
    }
};


// Save / Load system

class CharacterPersistence {
public:
    static void saveToFile(const Character& c) {
        if (!exists("saves")) create_directory("saves");

        string filename = "saves/" + c.getName() + ".sav";
        ofstream ofs(filename);
        if (!ofs) throw runtime_error("Nie mozna zapisac pliku");

        ofs << c.getName() << "\n"
            << c.getHP() << "\n"
            << c.getAttackPower() << "\n"
            << c.getEnergy() << "\n";
    }

    static void loadFromFile(string& name, int& hp, int& attack, int& energy, const string& filename) {
        ifstream ifs(filename);
        if (!ifs) throw runtime_error("Nie mozna otworzyc pliku");

        getline(ifs, name);
        ifs >> hp >> attack >> energy;
    }
};

vector<string> listSaves() {
    vector<string> saves;

    if (!exists("saves")) create_directory("saves");

    for (auto& file : directory_iterator("saves")) {
        if (file.path().extension() == ".sav") {
            saves.push_back(file.path().filename().string());
        }
    }
    return saves;
}


// Game class

class Game {
    Repository<Character> enemyRepo;
    shared_ptr<Character> player;

public:
    Game(const Repository<Character>& enemiesTemplate) {
        for (auto& e : const_cast<Repository<Character>&>(enemiesTemplate).getAll()) {
            enemyRepo.add(e);
        }
    }

    void setPlayer(const shared_ptr<Character>& p) {
        player = p;
    }

    void createPlayer() {
        int choice;
        cout << "1. Wojownik\n2. Mag\nWybor: ";
        cin >> choice;

        string playerName;
        cout << "Podaj imie postaci: ";
        cin >> playerName;

        if (choice == 1) player = make_shared<Warrior>(playerName);
        else player = make_shared<Mage>(playerName);
    }

    void fight() {
        auto enemy = enemyRepo.getRandom();
        if (!enemy) {
            cout << "Brak przeciwnikow!\n";
            return;
        }

        auto enemyInstance = make_shared<Monster>(
            enemy->getName(), enemy->getHP(), enemy->getAttackPower()
        );

        cout << "\nNa twojej drodze staje " << enemyInstance->getName() << "!\n";

        while (player->isAlive() && enemyInstance->isAlive()) {

            cout << "\n--- TURA GRACZA ---\n";
            cout << "HP: " << player->getHP() << " | EN: " << player->getEnergy() << "\n";

            int action;
            cout << "1. Atak zwykly\n2. Atak specjalny\nWybor: ";
            cin >> action;

            if (action == 1) player->attack(*enemyInstance);
            else player->specialAttack(*enemyInstance);

            if (!enemyInstance->isAlive()) {
                cout << enemyInstance->getName() << " zostal pokonany!\n";
                player->restoreEnergy(20);
                return;
            }

            cout << "\n--- TURA PRZECIWNIKA ---\n";
            enemyInstance->attack(*player);

            if (!player->isAlive()) {
                cout << "Twoja postac zginela...\n";

                string filename = "saves/" + player->getName() + ".sav";
                if (exists(filename)) {
                    remove(filename);
                    cout << "Zapis postaci zostal usuniety.\n";
                }

                return;
            }

            player->restoreEnergy(10);
        }
    }

    void savePlayer() {
        CharacterPersistence::saveToFile(*player);
        cout << "Zapisano postac.\n";
    }
};


// Game loop

void gameLoop(Game& game) {
    while (true) {
        game.fight();

        cout << "\n1. Walcz dalej\n2. Zapisz i wroc do menu\nWybor: ";
        int choice;
        cin >> choice;

        if (choice == 2) {
            game.savePlayer();
            return;
        }
    }
}


// Load game

bool loadGame(Game& game) {
    auto saves = listSaves();

    if (saves.empty()) {
        cout << "Brak zapisow!\n";
        return false;
    }

    cout << "Dostepne zapisy:\n";
    for (int i = 0; i < saves.size(); i++) {
        cout << i + 1 << ". " << saves[i] << "\n";
    }

    cout << "Wybierz zapis: ";
    int choice;
    cin >> choice;

    if (choice < 1 || choice > saves.size()) {
        cout << "Niepoprawny wybor!\n";
        return false;
    }

    string filename = "saves/" + saves[choice - 1];

    string name;
    int hp, atk, energy;

    try {
        CharacterPersistence::loadFromFile(name, hp, atk, energy, filename);

        cout << "Wczytano postac: " << name << "\n";
        cout << "Wybierz klase:\n1. Wojownik\n2. Mag\nWybor: ";

        int cls;
        cin >> cls;

        shared_ptr<Character> loaded;
        if (cls == 1) loaded = make_shared<Warrior>(name);
        else loaded = make_shared<Mage>(name);

        loaded->setHP(hp);
        loaded->setAttackPower(atk);
        loaded->setEnergy(energy);

        game.setPlayer(loaded);
        return true;

    }
    catch (...) {
        cout << "Nie udalo sie wczytac zapisu.\n";
        return false;
    }
}


// Main menu

int main() {
    Repository<Character> enemyRepo;
    enemyRepo.add(make_shared<Monster>("Goblin", 60, 8));
    enemyRepo.add(make_shared<Monster>("Ork", 90, 12));
    enemyRepo.add(make_shared<Monster>("Troll", 120, 15));
    enemyRepo.add(make_shared<Monster>("Smok", 200, 25));

    Game game(enemyRepo);

    while (true) {
        cout << "\n=== MENU GLOWNE ===\n";
        cout << "1. Nowa gra\n";
        cout << "2. Wczytaj gre\n";
        cout << "3. Wyjscie\n";
        cout << "Wybor: ";

        int choice;
        cin >> choice;

        if (choice == 1) {
            game.createPlayer();
            gameLoop(game);
        }
        else if (choice == 2) {
            if (loadGame(game)) {
                gameLoop(game);
            }
        }
        else if (choice == 3) {
            cout << "Do zobaczenia!\n";
            break;
        }
    }

    return 0;
}