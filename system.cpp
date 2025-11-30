// --- HEADER FILES & NAMESPACE ---
// These lines include necessary libraries for input/output, data structures (vector, string),
// file handling, time manipulation, and platform-specific functions (like system("cls")).
#include <iostream>
#include <vector>
#include <string>
#include <fstream>
#include <iomanip>
#include <limits>
#include <chrono>      // For handling time-related features (voting timer)
#include <windows.h>   // For Windows-specific functions like Sleep()
#include <conio.h>     // For console input/output, specifically _getch() and _kbhit()

using namespace std;

// --- DATA STRUCTURES ---

// The User struct defines the data structure for storing voter information.
// Each user has a unique username, a password for authentication, and a boolean
// flag to track whether they have already cast their vote.
struct User {
    string username;
    string password;
    bool hasVoted;
};

// The Candidate struct defines the data structure for storing candidate information.
// Each candidate has a name and an integer to count the number of votes they have received.
struct Candidate {
    string name;
    int voteCount;
};

// --- MAIN SYSTEM CLASS ---

// The VotingSystem class encapsulates all the logic and data for the voting application.
// It manages users, candidates, file operations, and the overall voting process.
class VotingSystem {
private:
    // --- PRIVATE MEMBERS ---
    // These variables store the state of the system.
    vector<User> users;                                   // Stores all registered user data.
    vector<Candidate> candidates;                         // Stores all candidate data.
    const string userFile = "users.txt";                  // Filename for storing user data.
    const string candidateFile = "candidates.txt";        // Filename for storing candidate data.
    const string statusFile = "status.txt";               // Filename for storing the voting status and timer.
    bool votingOpen;                                      // Flag to indicate if voting is currently active.
    std::chrono::system_clock::time_point votingEndTime;  // Stores the exact time when voting should automatically close.
    bool timerSet;                                        // Flag to check if a voting duration has been set.

    // --- FILE HANDLING ---

    // The loadData method reads user, candidate, and voting status information
    // from their respective text files ("users.txt", "candidates.txt", "status.txt").
    // This ensures data persistence between application runs. It's designed to
    // handle cases where files might not exist or contain corrupted data.
    void loadData() {
        users.clear();
        candidates.clear();

        // Load Users
        ifstream uFile(userFile);
        if (uFile.is_open()) {
            User tempUser;
            while (uFile >> tempUser.username >> tempUser.password >> tempUser.hasVoted) {
                users.push_back(tempUser);
            }
            uFile.close();
        }

        // Load Candidates
        ifstream cFile(candidateFile);
        if (cFile.is_open()) {
            Candidate tempCand;
            string line;
            while (getline(cFile, tempCand.name)) {
                if (getline(cFile, line)) {
                    try {
                        tempCand.voteCount = stoi(line);
                        candidates.push_back(tempCand);
                    } catch (const std::invalid_argument& e) {
                        // Silently ignore corrupted entries
                    }
                }
            }
            cFile.close();
        }

        // Load Voting Status
        ifstream sFile(statusFile);
        if (sFile.is_open()) {
            long long timeSinceEpoch;
            sFile >> votingOpen >> timerSet >> timeSinceEpoch;
            votingEndTime = std::chrono::system_clock::from_time_t(timeSinceEpoch);
            sFile.close();
        } else {
            votingOpen = true; // Default to open
            timerSet = false;
        }
    }

    // The saveData method writes the current state of the system (users, candidates,
    // and voting status) back to the text files. This is called after any action
    // that modifies the system's state, such as adding a candidate, casting a vote,
    // or changing the voting status.
    void saveData() {
        ofstream uFile(userFile);
        for (const auto& user : users) {
            uFile << user.username << " " << user.password << " " << user.hasVoted << endl;
        }
        uFile.close();

        ofstream cFile(candidateFile);
        for (const auto& cand : candidates) {
            cFile << cand.name << endl << cand.voteCount << endl;
        }
        cFile.close();

        ofstream sFile(statusFile);
        auto timeSinceEpoch = std::chrono::system_clock::to_time_t(votingEndTime);
        sFile << votingOpen << " " << timerSet << " " << timeSinceEpoch << endl;
        sFile.close();
    }

public:
    // The constructor for the VotingSystem class.
    // It immediately calls loadData() to initialize the system's state from files.
    // If no users are found (e.g., on the first run), it creates a default set of
    // users (admin, user1, user2) and saves them.
    VotingSystem() {
        loadData();
        if (users.empty()) {
            users.push_back({"admin", "admin123", false});
            users.push_back({"user1", "pass1", false});
            users.push_back({"user2", "pass2", false});
            saveData();
        }
    }

    // --- CORE FEATURES ---

    // This method checks if a voting timer is active and if the current time has passed
    // the set end time. If so, it automatically closes the voting and saves the new status.
    // This is crucial for enforcing a timed voting period.
    void checkVotingStatus() {
        if (timerSet && votingOpen && std::chrono::system_clock::now() > votingEndTime) {
            cout << "\n[!] Voting period has ended automatically.\n";
            votingOpen = false;
            saveData();
            _getch(); 
        }
    }

    // If a timer is set, this function displays a live countdown showing the
    // remaining minutes and seconds until the voting period ends.
    void displayTimer() {
        if (timerSet && votingOpen) {
            auto now = std::chrono::system_clock::now();
            if (now < votingEndTime) {
                auto remaining = std::chrono::duration_cast<std::chrono::seconds>(votingEndTime - now).count();
                long long mins = remaining / 60;
                long long secs = remaining % 60;
                cout << "=================================\n";
                cout << "   VOTING CLOSES IN: " << setfill('0') << setw(2) << mins << ":" << setfill('0') << setw(2) << secs << "   \n";
                cout << "=================================\n\n";
            }
        }
    }

   // This method calculates and displays the election results. It shows a table with
   // each candidate, their vote count, and their percentage of the total votes.
   // It also determines and announces the winner or if there is a tie.
   void displayResults() {
        cout << "\n--- ELECTION RESULTS ---\n";
        if (candidates.empty()) {
            cout << "No candidates have been added.\n";
            return;
        }

        int totalVotes = 0;
        for (const auto& c : candidates) totalVotes += c.voteCount;

        int maxVotes = -1;
        string winner = "None";
        bool tie = false;

        cout << setfill(' '); 
        cout << left << setw(25) << "Candidate" << setw(10) << "Votes" << "Percentage" << endl;
        cout << "--------------------------------------------------\n";

        for (const auto& c : candidates) {
            double percent = (totalVotes == 0) ? 0.0 : (static_cast<double>(c.voteCount) / totalVotes) * 100;
            cout << left << setw(25) << c.name << setw(10) << c.voteCount << fixed << setprecision(2) << percent << "%" << endl;

            if (c.voteCount > maxVotes) {
                maxVotes = c.voteCount;
                winner = c.name;
                tie = false;
            } else if (c.voteCount == maxVotes && maxVotes > 0) {
                winner += " & " + c.name;
                tie = true;
            }
        }
        cout << "\nTotal Votes Cast: " << totalVotes << endl;
        cout << (tie ? "Tied Leaders: " : "Winner: ") << winner << endl;
    }

    // The adminPanel provides a menu for administrative functions.
    // It is password-protected. From here, an admin can:
    // 1. Add new candidates.
    // 2. View live election statistics.
    // 3. Manually open or close the voting period.
    // 4. Set a duration for the voting period.
    // 5. Reset the entire election (clear candidates and all votes).
    void adminPanel() {
        string password;
        cout << "\nEnter Admin Password: ";
        cin >> password;

        if (password != "admin123") {
            cout << "Invalid Admin Password!\n";
            return;
        }

        int choice;
        do {
            system("cls");
            cout << "\n--- ADMIN PANEL ---\n";
            cout << "1. Add Candidate\n";
            cout << "2. View Live Stats\n";
            cout << "3. Toggle Voting (Current: " << (votingOpen ? "OPEN" : "CLOSED") << ")\n";
            cout << "4. Set Voting Duration (in seconds)\n";
            cout << "5. Reset All Election Data\n";
            cout << "6. Back to Main Menu\n";
            cout << "Choice: ";
            cin >> choice;

            switch (choice) {
            case 1: {
                string name;
                cout << "Enter Candidate Name: ";
                cin.ignore(numeric_limits<streamsize>::max(), '\n');
                getline(cin, name);
                candidates.push_back({name, 0});
                saveData();
                cout << "Candidate added.\n";
                break;
            }
            case 2:
                displayResults();
                break;
            case 3:
                votingOpen = !votingOpen;
                if (!votingOpen) timerSet = false; 
                saveData();
                cout << "Voting is now " << (votingOpen ? "OPEN" : "CLOSED") << ".\n";
                break;
            case 4: {
                if (!votingOpen) {
                    cout << "Cannot set a timer when voting is closed.\n";
                } else {
                    int seconds;
                    cout << "Enter duration in seconds: ";
                    cin >> seconds;
                    if (seconds > 0) {
                        votingEndTime = std::chrono::system_clock::now() + std::chrono::seconds(seconds);
                        timerSet = true;
                        saveData();
                        cout << "Voting will close in " << seconds << " seconds.\n";
                    } else {
                        cout << "Invalid duration.\n";
                    }
                }
                break;
            }
            case 5:
                candidates.clear();
                for(auto &u : users) u.hasVoted = false;
                saveData();
                cout << "System reset: All candidates cleared and votes reset.\n";
                break;
            case 6:
                return;
            default:
                cout << "Invalid choice.\n";
            }
            cout << "\nPress any key to continue...";
            _getch();
        } while (choice != 6);
    }

    // The voterPanel handles the process for a user to cast a vote.
    // It first checks if voting is open. It then prompts the user for their
    // username and password. Upon successful login, it checks if they have already voted.
    // If not, it displays the list of candidates and allows them to cast their vote.
    // The panel includes a live timer and automatically closes if the time runs out.
    void voterPanel() {
        if (!votingOpen) {
            cout << "\n[!] Voting is currently CLOSED.\n";
            displayResults();
            return;
        }

        string username, password;
        cout << "\n--- VOTER LOGIN ---\n";
        cout << "Username: ";
        cin >> username;
        cout << "Password: ";
        cin >> password;

        int userIndex = -1;
        for (size_t i = 0; i < users.size(); ++i) {
            if (users[i].username == username && users[i].password == password) {
                userIndex = i;
                break;
            }
        }

        if (userIndex == -1) {
            cout << "Invalid credentials!\n";
            return;
        }

        if (users[userIndex].hasVoted) {
            cout << "You have already voted!\n";
            return;
        }

        if (candidates.empty()) {
            cout << "No candidates are available.\n";
            return;
        }

        // --- Live Voting Process with Timer ---
        while (true) {
            checkVotingStatus();
            if (!votingOpen) {
                cout << "\nTime's up! Voting has just closed.\n";
                return;
            }

            system("cls");
            cout << "Welcome, " << username << "!\n";
            displayTimer(); 
            cout << "--- BALLOT ---\n";
            for (size_t i = 0; i < candidates.size(); ++i) {
                cout << i + 1 << ". " << candidates[i].name << endl;
            }
            cout << "\nEnter number to vote: ";

            if (_kbhit()) { 
                int voteChoice;
                cin >> voteChoice;

                if (!cin.fail() && voteChoice >= 1 && voteChoice <= candidates.size()) {
                    candidates[voteChoice - 1].voteCount++;
                    users[userIndex].hasVoted = true;
                    saveData();
                    cout << "Vote cast successfully! Thank you.\n";
                    return; 
                } else {
                    cin.clear();
                    cin.ignore(numeric_limits<streamsize>::max(), '\n');
                    cout << "Invalid choice. Please try again.\n";
                    
                    
                    Sleep(1000); 
                }
            }
            Sleep(200); 
        }
    }
};

// --- MAIN FUNCTION ---
// This is the entry point of the program. It creates an instance of the VotingSystem
// and enters a loop to display the main menu, from which the user can choose to
// log in as a voter, access the admin panel, or exit the application.
int main() {
    VotingSystem sys;
    int choice;

    while (true) {
        system("cls");
        sys.checkVotingStatus();

        cout << "\n=================================\n";
        cout << "   AUTOMATED VOTING SYSTEM\n";
        cout << "=================================\n";
        cout << "1. Voter Login\n";
        cout << "2. Administrator Panel\n";
        cout << "3. Exit\n";
        cout << "Enter choice: ";

        cin >> choice;

        if (cin.fail()) {
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            choice = -1; 
        }

        switch (choice) {
        case 1:
            sys.voterPanel();
            break;
        case 2:
            sys.adminPanel();
            break;
        case 3:
            cout << "Exiting system...\n";
            return 0;
        default:
            cout << "Invalid choice.\n";
        }

        cout << "\nPress any key to return to the main menu...";
        _getch();
    }
}