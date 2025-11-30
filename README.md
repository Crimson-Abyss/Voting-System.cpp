# Automated Voting System Documentation

## 1. Project Overview

The Automated Voting System is a console-based C++ application designed to simulate a simple and secure electronic voting process. It provides a clear separation between an administrator role and a voter role. The system is built to be persistent, meaning all data, including user information, candidate lists, and voting status, is saved to text files and reloaded each time the application starts.

Key features include dynamic candidate management, timed voting sessions, live result tracking, and a secure login mechanism for both admins and voters.

## 2. System Features

### Administrator Features
- **Password Protection**: The admin panel is secured with a hardcoded password.
- **Candidate Management**: Admins can add new candidates to the ballot at any time.
- **Voting Control**: Admins can manually open or close the voting period.
- **Timed Voting**: Admins can set a specific duration (in seconds) for how long the voting will remain open. The system will automatically close voting when the timer expires.
- **Live Statistics**: Admins can view real-time election results, including vote counts and percentages for each candidate.
- **System Reset**: Admins have the ability to reset the entire election, which clears all candidates and resets the "voted" status for all users.

### Voter Features
- **Secure Login**: Voters must log in with a unique username and password to access the ballot.
- **Vote Integrity**: The system prevents users from voting more than once.
- **Live Voting Environment**: When a voter logs in, they enter a live session. They can see the remaining time if a timer is active and must cast their vote before it runs out.
- **Clear Ballot**: Voters are presented with a simple, numbered list of candidates to choose from.
- **View Final Results**: Once voting is closed, the final results are displayed to any user attempting to log in.

## 3. System Architecture

The application is encapsulated within a single class, `VotingSystem`, which manages all data and logic.

### 3.1. Data Structures

- **`struct User`**: Represents a single voter. It contains:
    - `username` (string): The voter's unique identifier.
    - `password` (string): The voter's password for authentication.
    - `hasVoted` (bool): A flag that tracks if the user has already cast a vote.

- **`struct Candidate`**: Represents a single candidate on the ballot. It contains:
    - `name` (string): The candidate's full name.
    - `voteCount` (int): The total number of votes the candidate has received.

### 3.2. Data Persistence (File Handling)

The system's state is saved across sessions using three plain text files:

- **`users.txt`**: Stores the list of all registered users. Each line represents one user in the format: `username password hasVoted`.
    - Example: `user1 pass1 0`

- **`candidates.txt`**: Stores the list of candidates. The data for each candidate spans two lines: the first for the name and the second for the vote count.
    - Example:
        ```
        CandidateA
        5
        ```

- **`status.txt`**: Stores the global state of the voting process. It's a single line containing three values: `votingOpen timerSet votingEndTime`.
    - `votingOpen` (bool): `1` if voting is open, `0` if closed.
    - `timerSet` (bool): `1` if a timer is active, `0` otherwise.
    - `votingEndTime` (long long): The timestamp (time since epoch) when the voting period automatically ends.

The `loadData()` and `saveData()` methods are responsible for reading from and writing to these files, ensuring data integrity between application runs.

## 4. Core Components and Logic

### `main()` function
This is the entry point of the program. It creates an instance of the `VotingSystem` class and runs an infinite loop to display the main menu. It handles user input to navigate to the Voter Login, the Administrator Panel, or to exit the application. It also performs input validation to prevent crashes from non-integer inputs.

### `VotingSystem()` (Constructor)
When a `VotingSystem` object is created, the constructor immediately calls `loadData()` to populate the system with the latest saved information. If it detects that `users.txt` is empty (as it would be on the first run), it creates a default set of users (including an `admin`) and saves them.

### `adminPanel()`
This method provides the interface for all administrative tasks. It first prompts for the admin password. If correct, it displays a menu of options. It uses a `switch` statement to handle admin choices, calling other methods or modifying system state variables like `votingOpen` and `candidates` before saving the changes with `saveData()`.

### `voterPanel()`
This method manages the entire voting process for a single user.
1.  It first checks if voting is open. If not, it displays the final results and returns.
2.  It prompts for a username and password and validates them against the loaded user data.
3.  It checks if the authenticated user has already voted.
4.  If the user is eligible, it enters a "live voting" loop. Inside this loop:
    - It continuously checks if the voting timer has run out using `checkVotingStatus()`.
    - It displays the countdown timer and the ballot.
    - It uses `_kbhit()` to detect keyboard input without pausing the program, allowing the timer to run in the background.
    - Once a valid vote is cast, it updates the candidate's vote count, marks the user as `hasVoted`, saves the data, and exits the panel.

### `displayResults()`
This function calculates and neatly formats the election results. It computes the total votes cast and then, for each candidate, calculates their percentage of the total vote. It also determines the winner(s) and correctly identifies if a tie has occurred.

### `checkVotingStatus()` and `displayTimer()`
These two methods work together to manage the timed voting feature.
- `checkVotingStatus()` is called periodically to see if the current system time has surpassed the `votingEndTime`. If it has, it sets `votingOpen` to `false` and saves the state.
- `displayTimer()` calculates the remaining time in minutes and seconds and displays it in a formatted header, giving voters a sense of urgency.

## 5. How to Compile and Run

### Prerequisites
- A C++ compiler that supports the C++11 standard or later (for `std::chrono`). A common choice is g++.
- On Windows, the code uses `windows.h` and `conio.h`, so it must be compiled in a Windows environment (like MinGW or Visual Studio).

### Compilation
Open a terminal or command prompt in the project directory and run the following command:
```bash
g++ -o voting_system.exe system.cpp -static
```
This will compile `system.cpp` and create an executable file named `voting_system.exe`.

### Execution
To run the program, simply execute the compiled file:
```bash
.\voting_system.exe
```
The application will start, and the three data files (`users.txt`, `candidates.txt`, `status.txt`) will be created in the same directory if they don't already exist.