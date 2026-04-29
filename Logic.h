#ifndef LOGIC_H
#define LOGIC_H

/*
=============================================================================
  _____ __  __    _    ____ _____     ____ _   _ ___ ____  _____
 / ____|  \/  |  / \  |  _ \_   _|  / ___| | | |_ _|  _ \| ____|
 \__ \| |\/| | / _ \ | |_) || |   | |  _| | | || || | | |  _|
  ___) | |  | |/ ___ \|  _ < | |   | |_| | |_| || || |_| | |___
 |____/|_|  |_/_/   \_\_| \_\|_|    \____|\___/|___|____/|_____|

  Smart Academic Guide for Computer Science Students
  Version 2.0 — OOP Edition with Gamification & Quiz System
=============================================================================
*/

#include <iostream>
#include <string>
#include <vector>
#include <map>
#include <algorithm>
#include <ctime>
#include <iomanip>
#include <sstream>
#include <limits>

using namespace std;

// ============================================================
//  ANSI COLOR CODES
// ============================================================
#define RESET       "\033[0m"
#define BOLD        "\033[1m"
#define DIM         "\033[2m"
#define UNDERLINE   "\033[4m"
#define BLINK       "\033[5m"

// Foreground Colors
#define BLACK       "\033[30m"
#define RED         "\033[31m"
#define GREEN       "\033[32m"
#define YELLOW      "\033[33m"
#define BLUE        "\033[34m"
#define MAGENTA     "\033[35m"
#define CYAN        "\033[36m"
#define WHITE       "\033[37m"

// Bright Foreground Colors
#define BRIGHT_RED      "\033[91m"
#define BRIGHT_GREEN    "\033[92m"
#define BRIGHT_YELLOW   "\033[93m"
#define BRIGHT_BLUE     "\033[94m"
#define BRIGHT_MAGENTA  "\033[95m"
#define BRIGHT_CYAN     "\033[96m"
#define BRIGHT_WHITE    "\033[97m"

// Background Colors
#define BG_BLACK    "\033[40m"
#define BG_RED      "\033[41m"
#define BG_GREEN    "\033[42m"
#define BG_YELLOW   "\033[43m"
#define BG_BLUE     "\033[44m"
#define BG_MAGENTA  "\033[45m"
#define BG_CYAN     "\033[46m"
#define BG_WHITE    "\033[47m"

// ============================================================
//  UTILITY FUNCTIONS
// ============================================================
void clearScreen() {
#ifdef _WIN32
    system("cls");
#else
    system("clear");
#endif
}

void pressEnter() {
    cout << "\n" << DIM << "  [ Press ENTER to continue... ]" << RESET;
    cin.ignore(numeric_limits<streamsize>::max(), '\n');
    cin.get();
}

void printLine(char ch = '=', int width = 70) {
    cout << BRIGHT_BLUE;
    for (int i = 0; i < width; i++) cout << ch;
    cout << RESET << "\n";
}

void printTitle(const string& title, const string& color = BRIGHT_CYAN) {
    int width = 70;
    int padding = (width - (int)title.size() - 4) / 2;
    printLine();
    cout << BRIGHT_BLUE << "||" << color << BOLD;
    for (int i = 0; i < padding; i++) cout << " ";
    cout << title;
    for (int i = 0; i < padding + ((width - (int)title.size() - 4) % 2); i++) cout << " ";
    cout << RESET << BRIGHT_BLUE << "||" << RESET << "\n";
    printLine();
}

void printBox(const string& text, const string& color = BRIGHT_WHITE) {
    int width = 66;
    cout << BRIGHT_BLUE << "  +" << string(width, '-') << "+" << RESET << "\n";
    cout << BRIGHT_BLUE << "  | " << color << left << setw(width - 1) << text << RESET << BRIGHT_BLUE << "|" << RESET << "\n";
    cout << BRIGHT_BLUE << "  +" << string(width, '-') << "+" << RESET << "\n";
}

void printSuccess(const string& msg) {
    cout << "\n  " << BG_GREEN << BLACK << BOLD << "  ✓ " << msg << "  " << RESET << "\n";
}

void printError(const string& msg) {
    cout << "\n  " << BG_RED << BRIGHT_WHITE << BOLD << "  ✗ " << msg << "  " << RESET << "\n";
}

void printWarning(const string& msg) {
    cout << "\n  " << BG_YELLOW << BLACK << BOLD << "  ⚠ " << msg << "  " << RESET << "\n";
}

void printInfo(const string& msg) {
    cout << "\n  " << BRIGHT_CYAN << "  ℹ " << msg << RESET << "\n";
}

int getIntInput(int min, int max) {
    int choice;
    while (true) {
        cout << "\n  " << BRIGHT_YELLOW << "➤ Your choice: " << RESET;
        if (cin >> choice && choice >= min && choice <= max) {
            cin.ignore();
            return choice;
        }
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        printError("Invalid input. Please enter a number between " + to_string(min) + " and " + to_string(max));
    }
}

string getStringInput(const string& prompt) {
    cout << "\n  " << BRIGHT_YELLOW << "➤ " << prompt << ": " << RESET;
    string input;
    getline(cin, input);
    return input;
}

void printProgressBar(int current, int total, int width = 40) {
    float ratio = (float)current / total;
    int filled = (int)(ratio * width);
    cout << "  [";
    cout << BRIGHT_GREEN;
    for (int i = 0; i < filled; i++) cout << "█";
    cout << DIM;
    for (int i = filled; i < width; i++) cout << "░";
    cout << RESET << "] " << BRIGHT_YELLOW << (int)(ratio * 100) << "%" << RESET;
}

// ============================================================
//  DATA STRUCTURES
// ============================================================

struct QuizQuestion {
    string question;
    vector<string> options;
    int correctAnswer; // 1-based
    string explanation;
};

struct CourseResource {
    string title;
    string url;
    string type; // "Video", "Course", "Article", "Tutorial"
    int xpReward;
    vector<QuizQuestion> quiz;
};

struct Subject {
    string name;
    string description;
    vector<string> skillsGained;
    vector<string> companiesThatValue;
    string difficulty; // "Beginner", "Intermediate", "Advanced"
    int xpReward;
};

struct CareerTrack {
    string name;
    string emoji;
    string description;
    vector<string> requiredSkills;
    vector<string> subjectNames;
    vector<CourseResource> courses;
    string averageSalary;
    vector<string> topCompanies;
    string color;
};

struct Achievement {
    string name;
    string description;
    string emoji;
    int xpRequired;
    bool unlocked;
};

// ============================================================
//  STUDENT CLASS
// ============================================================
class Student {
private:
    string name;
    string university;
    int year;
    int totalXP;
    int streak; // days
    time_t lastStudyTime;
    vector<string> completedSubjects;
    vector<string> completedCourses;
    vector<string> unlockedAchievements;
    string selectedTrack;
    int level;
    int quizScore;
    int quizzesCompleted;

public:
    Student() : totalXP(0), streak(0), lastStudyTime(0), level(1),
        quizScore(0), quizzesCompleted(0), year(1) {
    }

    Student(string n, string u, int y) : name(n), university(u), year(y),
        totalXP(0), streak(1), lastStudyTime(time(0)), level(1),
        quizScore(0), quizzesCompleted(0) {
    }

    // Getters
    string getName() const { return name; }
    string getUniversity() const { return university; }
    int getYear() const { return year; }
    int getXP() const { return totalXP; }
    int getStreak() const { return streak; }
    int getLevel() const { return level; }
    string getTrack() const { return selectedTrack; }
    int getQuizScore() const { return quizScore; }
    int getQuizzesCompleted() const { return quizzesCompleted; }
    vector<string> getCompletedSubjects() const { return completedSubjects; }
    vector<string> getCompletedCourses() const { return completedCourses; }
    vector<string> getAchievements() const { return unlockedAchievements; }

    // XP and Level System
    int getXPForNextLevel() const { return level * 500; }
    int getCurrentLevelXP() const { return totalXP % 500; }

    void addXP(int xp) {
        totalXP += xp;
        int newLevel = (totalXP / 500) + 1;
        if (newLevel > level) {
            level = newLevel;
            printLevelUp();
        }
    }

    void printLevelUp() {
        cout << "\n";
        printLine('*');
        cout << BRIGHT_YELLOW << BOLD;
        cout << "  🎉  LEVEL UP! You are now Level " << level << "!  🎉\n";
        cout << RESET;
        printLine('*');
    }

    string getLevelTitle() const {
        if (level == 1) return "🌱 Freshman Coder";
        if (level == 2) return "💻 Code Apprentice";
        if (level == 3) return "⚙️  Algorithm Seeker";
        if (level == 4) return "🔧 System Builder";
        if (level == 5) return "🚀 Tech Explorer";
        if (level == 6) return "🌟 Senior Dev";
        if (level == 7) return "🏆 Code Master";
        if (level >= 8) return "👑 CS Legend";
        return "Unknown";
    }

    void completeSubject(const string& subjectName, int xp) {
        if (find(completedSubjects.begin(), completedSubjects.end(), subjectName) == completedSubjects.end()) {
            completedSubjects.push_back(subjectName);
            addXP(xp);
            lastStudyTime = time(0);
            streak++;
        }
    }

    void completeCourse(const string& courseName, int xp) {
        if (find(completedCourses.begin(), completedCourses.end(), courseName) == completedCourses.end()) {
            completedCourses.push_back(courseName);
            addXP(xp);
            lastStudyTime = time(0);
            streak++;
        }
    }

    void addQuizScore(int correct, int total) {
        quizScore += correct;
        quizzesCompleted += total;
    }

    void setTrack(const string& track) { selectedTrack = track; }

    void unlockAchievement(const string& achievement) {
        if (find(unlockedAchievements.begin(), unlockedAchievements.end(), achievement) == unlockedAchievements.end()) {
            unlockedAchievements.push_back(achievement);
        }
    }

    bool hasCompleted(const string& name) const {
        return find(completedSubjects.begin(), completedSubjects.end(), name) != completedSubjects.end() ||
            find(completedCourses.begin(), completedCourses.end(), name) != completedCourses.end();
    }

    void checkStreak() {
        time_t now = time(0);
        double diff = difftime(now, lastStudyTime) / (60 * 60 * 24);
        if (diff > 7 && lastStudyTime != 0) {
            streak = 0;
            printWarning("Your streak has been reset! You haven't studied in over a week.");
        }
    }

    void displayProfile() const {
        printTitle("🎓  STUDENT PROFILE  🎓", BRIGHT_CYAN);
        cout << "\n";
        cout << BRIGHT_CYAN << "  👤 Name         : " << BRIGHT_WHITE << name << RESET << "\n";
        cout << BRIGHT_CYAN << "  🏫 University   : " << BRIGHT_WHITE << university << RESET << "\n";
        cout << BRIGHT_CYAN << "  📅 Year         : " << BRIGHT_WHITE << year << RESET << "\n";
        cout << BRIGHT_CYAN << "  🎯 Career Track : " << BRIGHT_YELLOW << (selectedTrack.empty() ? "Not selected yet" : selectedTrack) << RESET << "\n";
        cout << "\n";
        printLine('-');
        cout << BRIGHT_YELLOW << "  ⭐ Level        : " << BOLD << level << " — " << getLevelTitle() << RESET << "\n";
        cout << BRIGHT_GREEN << "  💎 Total XP     : " << BOLD << totalXP << " XP" << RESET << "\n";
        cout << BRIGHT_MAGENTA << "  🔥 Streak       : " << BOLD << streak << " sessions" << RESET << "\n";
        cout << BRIGHT_BLUE << "  📚 Subjects Done: " << BOLD << completedSubjects.size() << RESET << "\n";
        cout << BRIGHT_BLUE << "  🎥 Courses Done : " << BOLD << completedCourses.size() << RESET << "\n";
        cout << BRIGHT_CYAN << "  🧠 Quiz Accuracy: ";
        if (quizzesCompleted > 0)
            cout << BOLD << (quizScore * 100 / quizzesCompleted) << "%" << RESET << " (" << quizScore << "/" << quizzesCompleted << ")\n";
        else
            cout << BRIGHT_WHITE << "No quizzes taken yet\n" << RESET;
        cout << BRIGHT_GREEN << "  🏆 Achievements : " << BOLD << unlockedAchievements.size() << RESET << "\n";
        cout << "\n";

        // XP Progress Bar
        int xpInLevel = totalXP % 500;
        int xpNeeded = 500;
        cout << "  XP Progress to Next Level:\n  ";
        printProgressBar(xpInLevel, xpNeeded);
        cout << "  (" << xpInLevel << "/" << xpNeeded << " XP)\n\n";
        printLine();
    }
};

// ============================================================
//  DATABASE CLASS (Stores all subjects, tracks, resources)
// ============================================================
class AcademicDatabase {
public:
    vector<Subject> subjects;
    vector<CareerTrack> tracks;
    vector<Achievement> achievements;

    AcademicDatabase() {
        initSubjects();
        initTracks();
        initAchievements();
    }

    void initSubjects() {
        subjects = {
            {
                "Data Structures",
                "Study of arrays, linked lists, trees, graphs, stacks, queues, and hash tables. The backbone of efficient programming.",
                {"Problem Solving", "Algorithm Design", "Memory Management", "Code Optimization"},
                {"Google", "Meta", "Amazon", "Microsoft", "Apple"},
                "Intermediate", 150
            },
            {
                "Algorithms",
                "Design and analysis of algorithms: sorting, searching, dynamic programming, greedy, divide & conquer.",
                {"Analytical Thinking", "Optimization", "Complexity Analysis"},
                {"Google", "Meta", "Uber", "LinkedIn", "Stripe"},
                "Advanced", 200
            },
            {
                "Operating Systems",
                "Process management, memory allocation, file systems, concurrency, and system calls.",
                {"System Design", "Concurrency", "Memory Management", "Linux/Unix"},
                {"Google", "Microsoft", "Intel", "NVIDIA", "Red Hat"},
                "Advanced", 200
            },
            {
                "Database Systems",
                "Relational databases, SQL, normalization, transactions, indexing, and NoSQL.",
                {"SQL", "Data Modeling", "Query Optimization", "Database Design"},
                {"Oracle", "Microsoft", "Salesforce", "Airbnb", "Uber"},
                "Intermediate", 150
            },
            {
                "Computer Networks",
                "TCP/IP, DNS, HTTP, routing protocols, network security basics.",
                {"Networking", "Security", "Protocol Design", "Troubleshooting"},
                {"Cisco", "Cloudflare", "Palo Alto", "Amazon AWS", "Google Cloud"},
                "Intermediate", 150
            },
            {
                "Linear Algebra",
                "Vectors, matrices, eigenvalues, transformations. Essential for AI/ML.",
                {"Mathematical Reasoning", "AI Foundations", "Data Transformation"},
                {"OpenAI", "DeepMind", "Tesla", "NVIDIA"},
                "Intermediate", 120
            },
            {
                "Probability & Statistics",
                "Distributions, hypothesis testing, Bayesian inference, regression.",
                {"Data Analysis", "Machine Learning", "Decision Making"},
                {"Google", "Netflix", "Airbnb", "Spotify"},
                "Intermediate", 120
            },
            {
                "Software Engineering",
                "SDLC, Agile, design patterns, version control, testing, CI/CD.",
                {"Team Collaboration", "Project Management", "Clean Code", "Git"},
                {"All Tech Companies", "Startups", "Consulting firms"},
                "Beginner", 100
            },
            {
                "Cybersecurity",
                "Cryptography, network security, vulnerability analysis, ethical hacking basics.",
                {"Security Analysis", "Penetration Testing", "Risk Assessment"},
                {"CrowdStrike", "Palo Alto Networks", "FireEye", "IBM Security"},
                "Advanced", 200
            },
            {
                "Machine Learning",
                "Supervised/unsupervised learning, neural networks, model evaluation.",
                {"Python", "TensorFlow", "Data Modeling", "Feature Engineering"},
                {"OpenAI", "Google Brain", "Meta AI", "Hugging Face"},
                "Advanced", 250
            }
        };
    }

    void initTracks() {
        tracks = {
            {
                "Software Development",
                "💻",
                "Build real-world applications, web systems, and scalable software solutions.",
                {"Problem Solving", "Clean Code", "OOP", "APIs", "Git", "Testing", "System Design"},
                {"Data Structures", "Algorithms", "Software Engineering", "Database Systems"},
                {
                    {
                        "CS50: Introduction to Computer Science",
                        "https://www.youtube.com/watch?v=8mAITcNt710",
                        "Video", 100,
                        {
                            {
                                "What does CS50 teach?",
                                {"Only Python programming", "Broad CS fundamentals including C, Python, SQL, and Web", "Only web development", "Only data science"},
                                2, "CS50 covers C, Python, SQL, HTML/CSS, JavaScript and more."
                            },
                            {
                                "Which language is used in CS50's first weeks?",
                                {"Java", "Python", "C", "JavaScript"},
                                3, "CS50 starts with C to teach low-level fundamentals."
                            }
                        }
                    },
                    {
                        "Object Oriented Programming in C++",
                        "https://www.youtube.com/watch?v=wN0x9eZLix4",
                        "Video", 120,
                        {
                            {
                                "Which of these is NOT a pillar of OOP?",
                                {"Encapsulation", "Polymorphism", "Recursion", "Inheritance"},
                                3, "The 4 pillars of OOP are Encapsulation, Abstraction, Inheritance, and Polymorphism."
                            },
                            {
                                "What does 'encapsulation' mean in OOP?",
                                {"Hiding data and exposing only what's necessary", "Inheriting from a parent class", "Overriding functions", "Creating multiple objects"},
                                1, "Encapsulation is bundling data and methods, hiding internal state from outside."
                            }
                        }
                    },
                    {
                        "Full Stack Web Development - The Odin Project",
                        "https://www.theodinproject.com",
                        "Course", 200,
                        {
                            {
                                "What does 'full stack' mean?",
                                {"Only frontend development", "Only backend development", "Both frontend and backend development", "Database administration only"},
                                3, "Full stack development covers both frontend (UI) and backend (server/database)."
                            }
                        }
                    },
                    {
                        "Git & GitHub Crash Course",
                        "https://www.youtube.com/watch?v=RGOj5yH7evk",
                        "Video", 80,
                        {
                            {
                                "What is a 'commit' in Git?",
                                {"Uploading to GitHub", "Saving a snapshot of your changes", "Creating a new branch", "Deleting a file"},
                                2, "A commit saves a snapshot of your project at that moment in time."
                            },
                            {
                                "What command creates a new branch?",
                                {"git new branch", "git branch <name>", "git create <name>", "git fork <name>"},
                                2, "'git branch <name>' creates a new branch."
                            }
                        }
                    }
                },
                "$85,000 - $150,000/year",
                {"Google", "Microsoft", "Amazon", "Meta", "Startups"},
                BRIGHT_BLUE
            },
            {
                "Data Science",
                "📊",
                "Analyze data, build predictive models, and extract insights to drive business decisions.",
                {"Python", "Statistics", "Machine Learning", "SQL", "Data Visualization", "Communication"},
                {"Probability & Statistics", "Linear Algebra", "Database Systems", "Machine Learning"},
                {
                    {
                        "Python for Data Science - FreeCodeCamp",
                        "https://www.youtube.com/watch?v=LHBE6Q9XlzI",
                        "Video", 150,
                        {
                            {
                                "Which Python library is most used for data manipulation?",
                                {"NumPy", "Pandas", "Matplotlib", "Scikit-learn"},
                                2, "Pandas is the primary library for data manipulation and analysis in Python."
                            },
                            {
                                "What does a DataFrame in Pandas represent?",
                                {"A list of numbers", "A 2D table of data with labeled axes", "A graph", "A machine learning model"},
                                2, "A DataFrame is a 2-dimensional labeled data structure like a spreadsheet."
                            }
                        }
                    },
                    {
                        "Statistics for Data Science",
                        "https://www.youtube.com/watch?v=xxpc-HPKN28",
                        "Video", 130,
                        {
                            {
                                "What does 'standard deviation' measure?",
                                {"The average value", "How spread out data is from the mean", "The middle value", "The most frequent value"},
                                2, "Standard deviation measures how spread out numbers are from the mean."
                            }
                        }
                    },
                    {
                        "Machine Learning Crash Course - Google",
                        "https://developers.google.com/machine-learning/crash-course",
                        "Course", 250,
                        {
                            {
                                "What is 'overfitting' in machine learning?",
                                {"The model performs well on new data", "The model memorizes training data but fails on new data", "The model is too simple", "Training takes too long"},
                                2, "Overfitting is when a model learns noise in training data and fails to generalize."
                            },
                            {
                                "Which of these is a supervised learning algorithm?",
                                {"K-Means Clustering", "PCA", "Linear Regression", "Autoencoders"},
                                3, "Linear Regression is a classic supervised learning algorithm."
                            }
                        }
                    },
                    {
                        "SQL for Data Analysis - Mode Analytics",
                        "https://mode.com/sql-tutorial",
                        "Tutorial", 100,
                        {
                            {
                                "What does SELECT DISTINCT do?",
                                {"Selects all rows", "Returns only unique values", "Deletes duplicate rows", "Counts rows"},
                                2, "SELECT DISTINCT filters out duplicate values from the result set."
                            }
                        }
                    }
                },
                "$90,000 - $160,000/year",
                {"Netflix", "Spotify", "Airbnb", "Google", "Amazon"},
                BRIGHT_MAGENTA
            },
            {
                "Cybersecurity",
                "🔐",
                "Protect systems, networks, and data from digital attacks. Be the shield of the digital world.",
                {"Network Security", "Ethical Hacking", "Cryptography", "Risk Analysis", "Linux", "Python"},
                {"Computer Networks", "Operating Systems", "Cybersecurity", "Database Systems"},
                {
                    {
                        "Ethical Hacking Full Course - FreeCodeCamp",
                        "https://www.youtube.com/watch?v=3Kq1MIfTWCE",
                        "Video", 200,
                        {
                            {
                                "What is 'penetration testing'?",
                                {"Hacking into systems illegally", "Authorized simulated attack to find vulnerabilities", "Installing antivirus software", "Monitoring network traffic"},
                                2, "Pen testing is authorized simulated attacks to find and fix security vulnerabilities."
                            },
                            {
                                "What does 'SQL Injection' attack do?",
                                {"Crashes the server", "Injects malicious SQL code to manipulate databases", "Steals passwords physically", "Overloads the network"},
                                2, "SQL Injection inserts malicious SQL into queries to access/modify databases."
                            }
                        }
                    },
                    {
                        "Cryptography Course - Khan Academy",
                        "https://www.khanacademy.org/computing/computer-science/cryptography",
                        "Course", 150,
                        {
                            {
                                "What is symmetric encryption?",
                                {"Using two different keys", "Using the same key for encryption and decryption", "Using no key", "Using public key only"},
                                2, "Symmetric encryption uses the same key for both encrypting and decrypting."
                            }
                        }
                    },
                    {
                        "Linux Command Line Basics",
                        "https://www.youtube.com/watch?v=ZtqBQ68cfJc",
                        "Video", 100,
                        {
                            {
                                "What does 'chmod 777' do in Linux?",
                                {"Deletes a file", "Gives all permissions to owner, group, and others", "Creates a directory", "Lists files"},
                                2, "chmod 777 grants read, write, and execute permissions to everyone."
                            },
                            {
                                "Which command shows active network connections?",
                                {"ls -la", "ps aux", "netstat -an", "cat /etc/hosts"},
                                3, "netstat -an displays all active network connections and ports."
                            }
                        }
                    },
                    {
                        "TryHackMe - Cybersecurity Practice Platform",
                        "https://tryhackme.com",
                        "Tutorial", 300,
                        {
                            {
                                "What does TryHackMe provide for learning?",
                                {"Only video lectures", "Hands-on labs and challenges in safe virtual environments", "Only certification exams", "Book PDFs"},
                                2, "TryHackMe provides browser-based labs for hands-on security learning."
                            }
                        }
                    }
                },
                "$95,000 - $170,000/year",
                {"CrowdStrike", "Palo Alto Networks", "IBM Security", "Government agencies", "Banks"},
                BRIGHT_RED
            },
            {
                "Artificial Intelligence",
                "🤖",
                "Build intelligent systems, neural networks, and AI applications that shape the future.",
                {"Python", "Linear Algebra", "Statistics", "Deep Learning", "TensorFlow", "Research Skills"},
                {"Linear Algebra", "Probability & Statistics", "Machine Learning", "Algorithms"},
                {
                    {
                        "Deep Learning Specialization - Andrew Ng",
                        "https://www.youtube.com/watch?v=CS4cs9xVecg",
                        "Video", 300,
                        {
                            {
                                "What is a neural network inspired by?",
                                {"Computer circuits", "The human brain's neuron structure", "Mathematical functions only", "Database tables"},
                                2, "Neural networks are loosely inspired by biological neurons in the brain."
                            },
                            {
                                "What is 'backpropagation'?",
                                {"Forward pass through layers", "Algorithm to update weights by propagating error backward", "Regularization technique", "Data preprocessing step"},
                                2, "Backpropagation computes gradients by propagating error from output to input layers."
                            }
                        }
                    },
                    {
                        "Intro to AI - MIT OpenCourseWare",
                        "https://ocw.mit.edu/courses/6-034-artificial-intelligence-fall-2010",
                        "Course", 250,
                        {
                            {
                                "What is the 'Turing Test'?",
                                {"A math exam", "A test of machine's ability to exhibit human-like intelligence", "A hardware benchmark", "A programming challenge"},
                                2, "The Turing Test assesses whether a machine can exhibit human-like intelligence."
                            }
                        }
                    },
                    {
                        "PyTorch Deep Learning - FreeCodeCamp",
                        "https://www.youtube.com/watch?v=V_xro1bcAuA",
                        "Video", 200,
                        {
                            {
                                "What is PyTorch primarily used for?",
                                {"Web development", "Deep learning and tensor computation", "Database management", "Game development"},
                                2, "PyTorch is a deep learning framework for building and training neural networks."
                            }
                        }
                    },
                    {
                        "Kaggle Learn - Intro to ML",
                        "https://www.kaggle.com/learn/intro-to-machine-learning",
                        "Tutorial", 150,
                        {
                            {
                                "What is Kaggle best known for?",
                                {"Cloud hosting", "Data science competitions and learning resources", "Web frameworks", "Game development"},
                                2, "Kaggle hosts data science competitions and provides datasets and learning resources."
                            }
                        }
                    }
                },
                "$110,000 - $200,000/year",
                {"OpenAI", "DeepMind", "Google Brain", "Meta AI", "NVIDIA"},
                BRIGHT_GREEN
            }
        };
    }

    void initAchievements() {
        achievements = {
                        {"First Steps",       "Complete your first subject",           "🌱", 0,   false},
                        {"Quiz Taker",        "Complete 3 quizzes",                    "🧠", 0,   false},
                        {"Knowledge Seeker",  "Reach 500 XP",                         "📚", 500, false},
                        {"Track Setter",      "Choose your career track",              "🎯", 0,   false},
                        {"Course Completer",  "Complete 2 courses",                    "🎥", 0,   false},
                        {"Rising Star",       "Reach Level 3",                         "⭐", 0,   false},
                        {"Streak Warrior",    "Achieve a 5-session streak",            "🔥", 0,   false},
                        {"XP Champion",       "Reach 1500 XP",                        "💎", 1500,false},
                        {"Master Learner",    "Complete 5 subjects",                   "🏆", 0,   false},
                        {"Quiz Champion",     "Achieve 80%+ quiz accuracy",            "🎯", 0,   false},
        };
    }

    Subject* findSubject(const string& name) {
        for (auto& s : subjects)
            if (s.name == name) return &s;
        return nullptr;
    }

    CareerTrack* findTrack(const string& name) {
        for (auto& t : tracks)
            if (t.name == name) return &t;
        return nullptr;
    }
};

// ============================================================
//  QUIZ ENGINE
// ============================================================
class QuizEngine {
public:
    static int runQuiz(const vector<QuizQuestion>& questions, Student& student) {
        if (questions.empty()) {
            printInfo("No quiz questions available for this resource.");
            return 0;
        }

        printTitle("🧠  KNOWLEDGE CHECK QUIZ  🧠", BRIGHT_YELLOW);
        cout << "\n  " << BRIGHT_WHITE << "Answer the following questions to prove you watched/studied!\n";
        cout << "  " << BRIGHT_CYAN << "Each correct answer earns you bonus XP!\n" << RESET << "\n";

        int correct = 0;
        int total = questions.size();

        for (int i = 0; i < (int)questions.size(); i++) {
            const QuizQuestion& q = questions[i];
            cout << "\n" << BRIGHT_YELLOW << "  Question " << (i + 1) << "/" << total << ":\n" << RESET;
            cout << "  " << BRIGHT_WHITE << BOLD << q.question << RESET << "\n\n";

            for (int j = 0; j < (int)q.options.size(); j++) {
                cout << "  " << BRIGHT_CYAN << "  [" << (j + 1) << "] " << RESET << q.options[j] << "\n";
            }

            int ans = getIntInput(1, q.options.size());

            if (ans == q.correctAnswer) {
                printSuccess("Correct! +" + to_string(20) + " XP");
                cout << "  " << GREEN << "  💡 " << q.explanation << RESET << "\n";
                correct++;
                student.addXP(20);
            }
            else {
                printError("Wrong answer!");
                cout << "  " << YELLOW << "  ✓ Correct answer was: " << q.options[q.correctAnswer - 1] << RESET << "\n";
                cout << "  " << DIM << "  💡 " << q.explanation << RESET << "\n";
            }
        }

        student.addQuizScore(correct, total);

        cout << "\n";
        printLine('-');
        cout << "\n  " << BRIGHT_YELLOW << BOLD << "  Quiz Results: " << correct << "/" << total << " correct\n" << RESET;

        int percentage = (correct * 100) / total;
        cout << "  ";
        printProgressBar(correct, total, 30);
        cout << "\n\n";

        if (percentage == 100) {
            printSuccess("PERFECT SCORE! You're a champion! Bonus +50 XP!");
            student.addXP(50);
        }
        else if (percentage >= 70) {
            printSuccess("Great job! You clearly studied the material!");
        }
        else if (percentage >= 50) {
            printWarning("Good attempt! Consider reviewing the material again.");
        }
        else {
            printError("You might want to re-watch the resource before continuing.");
        }

        return correct;
    }
};

// ============================================================
//  MAIN APPLICATION CLASS
// ============================================================
class SmartAcademicGuide {
private:
    Student* currentStudent;
    AcademicDatabase db;
    bool running;

    void checkAndUnlockAchievements() {
        for (auto& a : db.achievements) {
            if (a.unlocked) continue;
            bool unlock = false;

            if (a.name == "First Steps" && !currentStudent->getCompletedSubjects().empty()) unlock = true;
            if (a.name == "Track Setter" && !currentStudent->getTrack().empty()) unlock = true;
            if (a.name == "Course Completer" && currentStudent->getCompletedCourses().size() >= 2) unlock = true;
            if (a.name == "Rising Star" && currentStudent->getLevel() >= 3) unlock = true;
            if (a.name == "Streak Warrior" && currentStudent->getStreak() >= 5) unlock = true;
            if (a.name == "Knowledge Seeker" && currentStudent->getXP() >= 500) unlock = true;
            if (a.name == "XP Champion" && currentStudent->getXP() >= 1500) unlock = true;
            if (a.name == "Master Learner" && currentStudent->getCompletedSubjects().size() >= 5) unlock = true;
            if (a.name == "Quiz Taker" && currentStudent->getQuizzesCompleted() >= 3) unlock = true;
            if (a.name == "Quiz Champion" && currentStudent->getQuizzesCompleted() > 0 &&
                (currentStudent->getQuizScore() * 100 / currentStudent->getQuizzesCompleted()) >= 80) unlock = true;

            if (unlock) {
                a.unlocked = true;
                currentStudent->unlockAchievement(a.name);
                cout << "\n";
                printLine('~');
                cout << BRIGHT_YELLOW << BOLD << "  " << a.emoji << " ACHIEVEMENT UNLOCKED: " << a.name << "!\n";
                cout << RESET << "  " << a.description << "\n";
                printLine('~');
            }
        }
    }

    void splashScreen() {
        clearScreen();
        cout << "\n\n";
        cout << BRIGHT_CYAN << BOLD;
        cout << "   ███████╗███╗   ███╗ █████╗ ██████╗ ████████╗\n";
        cout << "   ██╔════╝████╗ ████║██╔══██╗██╔══██╗╚══██╔══╝\n";
        cout << "   ███████╗██╔████╔██║███████║██████╔╝   ██║   \n";
        cout << "   ╚════██║██║╚██╔╝██║██╔══██║██╔══██╗   ██║   \n";
        cout << "   ███████║██║ ╚═╝ ██║██║  ██║██║  ██║   ██║   \n";
        cout << "   ╚══════╝╚═╝     ╚═╝╚═╝  ╚═╝╚═╝  ╚═╝   ╚═╝   \n";
        cout << RESET;
        cout << BRIGHT_YELLOW << BOLD;
        cout << "    █████╗  ██████╗ █████╗ ██████╗ ███████╗███╗   ███╗██╗ ██████╗\n";
        cout << "   ██╔══██╗██╔════╝██╔══██╗██╔══██╗██╔════╝████╗ ████║██║██╔════╝\n";
        cout << "   ███████║██║     ███████║██║  ██║█████╗  ██╔████╔██║██║██║     \n";
        cout << "   ██╔══██║██║     ██╔══██║██║  ██║██╔══╝  ██║╚██╔╝██║██║██║     \n";
        cout << "   ██║  ██║╚██████╗██║  ██║██████╔╝███████╗██║ ╚═╝ ██║██║╚██████╗\n";
        cout << "   ╚═╝  ╚═╝ ╚═════╝╚═╝  ╚═╝╚═════╝ ╚══════╝╚═╝     ╚═╝╚═╝ ╚═════╝\n";
        cout << RESET;
        cout << "\n";
        printLine();
        cout << BRIGHT_WHITE << "        🎓 Smart Academic Guide for Computer Science Students 🎓\n";
        cout << "             Connect your studies to real career opportunities\n";
        printLine();
        cout << "\n";
        cout << BRIGHT_GREEN << "                       [ Developed with ❤️  in C++ ]\n" << RESET;
        cout << BRIGHT_CYAN << "                        Version 2.0 — OOP + Gamification\n\n" << RESET;
        pressEnter();
    }

    Student createStudent() {
        clearScreen();
        printTitle("🎓  WELCOME — CREATE YOUR PROFILE  🎓", BRIGHT_GREEN);
        cout << "\n  " << BRIGHT_WHITE << "Let's set up your student profile to personalize your journey!\n\n" << RESET;

        string name = getStringInput("Enter your full name");
        string university = getStringInput("Enter your university name");

        cout << "\n  " << BRIGHT_YELLOW << "➤ What year are you in? (1-4): " << RESET;
        int year = getIntInput(1, 4);

        Student s(name, university, year);

        clearScreen();
        printTitle("✅  PROFILE CREATED SUCCESSFULLY!  ✅", BRIGHT_GREEN);
        cout << "\n  " << BRIGHT_WHITE << "Welcome, " << BRIGHT_CYAN << BOLD << name << RESET << "!\n";
        cout << "  " << BRIGHT_WHITE << "Your academic journey starts now. Let's unlock your potential! 🚀\n\n";
        pressEnter();
        return s;
    }

    void showMainMenu() {
        clearScreen();
        printTitle("🏠  MAIN MENU  🏠", BRIGHT_CYAN);
        cout << "\n";
        cout << "  " << BRIGHT_CYAN << "👤 " << currentStudent->getName()
            << "  |  " << BRIGHT_YELLOW << "⭐ Level " << currentStudent->getLevel()
            << "  |  " << BRIGHT_GREEN << "💎 " << currentStudent->getXP() << " XP"
            << "  |  " << BRIGHT_MAGENTA << "🔥 " << currentStudent->getStreak() << " streak"
            << RESET << "\n\n";

        printLine('-');
        cout << "\n";
        cout << BRIGHT_WHITE << "  " << BG_BLUE << "  [1]  " << RESET << BRIGHT_BLUE << "  📚  Explore University Subjects\n\n" << RESET;
        cout << BRIGHT_WHITE << "  " << BG_MAGENTA << "  [2]  " << RESET << BRIGHT_MAGENTA << "  🎯  Career Tracks & Roadmaps\n\n" << RESET;
        cout << BRIGHT_WHITE << "  " << BG_GREEN << "  [3]  " << RESET << BRIGHT_GREEN << "  🎥  Learning Resources & Courses\n\n" << RESET;
        cout << BRIGHT_WHITE << "  " << BG_CYAN << "  [4]  " << RESET << BRIGHT_CYAN << "  👤  My Profile & Progress\n\n" << RESET;
        cout << BRIGHT_WHITE << "  " << BG_YELLOW << "  [5]  " << RESET << BRIGHT_YELLOW << "  🏆  Achievements & Leaderboard\n\n" << RESET;
        cout << BRIGHT_WHITE << "  " << BG_RED << "  [6]  " << RESET << BRIGHT_RED << "  🧪  Skills Assessment Quiz\n\n" << RESET;
        cout << BRIGHT_WHITE << "  " << "\033[47m" << BLACK << "  [0]  " << RESET << DIM << "  🚪  Exit Program\n\n" << RESET;
        printLine();
    }

    void exploreSubjects() {
        clearScreen();
        printTitle("📚  UNIVERSITY SUBJECTS  📚", BRIGHT_BLUE);
        cout << "\n  " << BRIGHT_WHITE << "Select a subject to learn how it connects to the real world:\n\n";

        for (int i = 0; i < (int)db.subjects.size(); i++) {
            Subject& s = db.subjects[i];
            bool done = currentStudent->hasCompleted(s.name);
            string diffColor = (s.difficulty == "Beginner") ? BRIGHT_GREEN :
                (s.difficulty == "Intermediate") ? BRIGHT_YELLOW : BRIGHT_RED;
            cout << "  " << (done ? BRIGHT_GREEN : BRIGHT_CYAN) << "[" << (i + 1) << "] "
                << BRIGHT_WHITE << s.name
                << diffColor << "  (" << s.difficulty << ")"
                << BRIGHT_YELLOW << "  +" << s.xpReward << " XP"
                << (done ? BRIGHT_GREEN + string("  ✓ COMPLETED") : "")
                << RESET << "\n";
        }
        cout << "\n  " << DIM << "[0] Back to Main Menu\n" << RESET;

        int choice = getIntInput(0, db.subjects.size());
        if (choice == 0) return;

        showSubjectDetail(db.subjects[choice - 1]);
    }

    void showSubjectDetail(Subject& s) {
        clearScreen();
        printTitle("📖  " + s.name + "  📖", BRIGHT_BLUE);
        cout << "\n";

        // Description
        cout << BRIGHT_CYAN << "  📝 Description:\n" << RESET;
        cout << "  " << BRIGHT_WHITE << s.description << "\n\n";

        // Difficulty
        string diffColor = (s.difficulty == "Beginner") ? BRIGHT_GREEN :
            (s.difficulty == "Intermediate") ? BRIGHT_YELLOW : BRIGHT_RED;
        cout << BRIGHT_CYAN << "  🎚️  Difficulty   : " << RESET << diffColor << s.difficulty << RESET << "\n";
        cout << BRIGHT_CYAN << "  💎 XP Reward    : " << RESET << BRIGHT_YELLOW << "+" << s.xpReward << " XP\n" << RESET;

        // Skills
        cout << "\n" << BRIGHT_GREEN << "  🔧 Skills You Gain:\n" << RESET;
        for (auto& sk : s.skillsGained)
            cout << "    " << BRIGHT_GREEN << "  ✦ " << RESET << sk << "\n";

        // Companies
        cout << "\n" << BRIGHT_MAGENTA << "  🏢 Companies That Value This:\n" << RESET;
        for (auto& c : s.companiesThatValue)
            cout << "    " << BRIGHT_MAGENTA << "  ➤ " << RESET << c << "\n";

        cout << "\n";
        printLine('-');

        bool alreadyDone = currentStudent->hasCompleted(s.name);
        if (!alreadyDone) {
            cout << "\n  " << BRIGHT_YELLOW << "[1] Mark as Completed (+" << s.xpReward << " XP)\n" << RESET;
            cout << "  " << DIM << "[0] Go Back\n" << RESET;
            int choice = getIntInput(0, 1);
            if (choice == 1) {
                currentStudent->completeSubject(s.name, s.xpReward);
                checkAndUnlockAchievements();
                printSuccess("Subject marked as completed! +" + to_string(s.xpReward) + " XP earned!");
                pressEnter();
            }
        }
        else {
            printSuccess("You have already completed this subject!");
            pressEnter();
        }
    }

    void showCareerTracks() {
        clearScreen();
        printTitle("🎯  CAREER TRACKS & ROADMAPS  🎯", BRIGHT_MAGENTA);
        cout << "\n  " << BRIGHT_WHITE << "Choose your path and see what it takes to get there:\n\n";

        for (int i = 0; i < (int)db.tracks.size(); i++) {
            CareerTrack& t = db.tracks[i];
            bool selected = (currentStudent->getTrack() == t.name);
            cout << "  " << (selected ? BRIGHT_YELLOW : t.color) << "[" << (i + 1) << "] "
                << t.emoji << "  " << t.name
                << (selected ? BRIGHT_YELLOW + string("  ← YOUR TRACK") : "")
                << "\n" << RESET;
            cout << "      " << DIM << t.description << "\n\n" << RESET;
        }
        cout << "  " << DIM << "[0] Back to Main Menu\n" << RESET;

        int choice = getIntInput(0, db.tracks.size());
        if (choice == 0) return;

        showTrackDetail(db.tracks[choice - 1]);
    }

    void showTrackDetail(CareerTrack& t) {
        clearScreen();
        printTitle(t.emoji + "  " + t.name + " ROADMAP  " + t.emoji, BRIGHT_MAGENTA);
        cout << "\n";

        cout << t.color << "  📋 " << t.description << "\n\n" << RESET;

        // Salary
        cout << BRIGHT_GREEN << "  💰 Average Salary : " << RESET << BRIGHT_WHITE << t.averageSalary << "\n\n";

        // Required Skills
        cout << BRIGHT_YELLOW << "  🔑 Required Skills:\n" << RESET;
        for (auto& sk : t.requiredSkills)
            cout << "    " << BRIGHT_YELLOW << "  ▶ " << RESET << sk << "\n";

        // Relevant Subjects
        cout << "\n" << BRIGHT_BLUE << "  📚 Relevant University Subjects:\n" << RESET;
        for (auto& sub : t.subjectNames) {
            bool done = currentStudent->hasCompleted(sub);
            cout << "    " << (done ? BRIGHT_GREEN : BRIGHT_BLUE) << "  " << (done ? "✓" : "○") << " " << sub
                << (done ? " (Completed)" : "") << RESET << "\n";
        }

        // Top Companies
        cout << "\n" << BRIGHT_MAGENTA << "  🏢 Top Companies Hiring:\n" << RESET;
        for (auto& c : t.topCompanies)
            cout << "    " << BRIGHT_MAGENTA << "  ⊕ " << RESET << c << "\n";

        cout << "\n";
        printLine('-');
        cout << "\n";
        bool isMyTrack = (currentStudent->getTrack() == t.name);
        cout << "  " << BRIGHT_CYAN << "[1] " << (isMyTrack ? "This is already your track!" : "Set this as MY Career Track") << "\n" << RESET;
        cout << "  " << BRIGHT_GREEN << "[2] Explore Courses for this Track\n" << RESET;
        cout << "  " << DIM << "[0] Go Back\n" << RESET;

        int choice = getIntInput(0, 2);
        if (choice == 1 && !isMyTrack) {
            currentStudent->setTrack(t.name);
            checkAndUnlockAchievements();
            printSuccess("Career track set to: " + t.name + "!");
            pressEnter();
        }
        else if (choice == 2) {
            showTrackCourses(t);
        }
    }

    void showLearningResources() {
        clearScreen();
        printTitle("🎥  LEARNING RESOURCES  🎥", BRIGHT_GREEN);
        cout << "\n";

        string track = currentStudent->getTrack();
        if (track.empty()) {
            printWarning("You haven't selected a career track yet! Showing all tracks.");
            cout << "\n  Choose a track to browse:\n\n";
            for (int i = 0; i < (int)db.tracks.size(); i++) {
                cout << "  " << db.tracks[i].color << "[" << (i + 1) << "] " << db.tracks[i].emoji << " " << db.tracks[i].name << RESET << "\n";
            }
            cout << "  " << DIM << "[0] Back\n" << RESET;
            int c = getIntInput(0, db.tracks.size());
            if (c == 0) return;
            showTrackCourses(db.tracks[c - 1]);
        }
        else {
            CareerTrack* t = db.findTrack(track);
            if (t) showTrackCourses(*t);
        }
    }

    void showTrackCourses(CareerTrack& t) {
        clearScreen();
        printTitle(t.emoji + "  " + t.name + " — COURSES  " + t.emoji, BRIGHT_GREEN);
        cout << "\n  " << BRIGHT_WHITE << "Browse and complete resources to earn XP!\n\n";

        for (int i = 0; i < (int)t.courses.size(); i++) {
            CourseResource& c = t.courses[i];
            bool done = currentStudent->hasCompleted(c.title);
            string typeColor = (c.type == "Video") ? BRIGHT_RED :
                (c.type == "Course") ? BRIGHT_BLUE : BRIGHT_YELLOW;
            cout << "  " << (done ? BRIGHT_GREEN : typeColor) << "[" << (i + 1) << "] "
                << RESET << BRIGHT_WHITE << c.title << "\n"
                << "       " << typeColor << "  [" << c.type << "]" << RESET
                << BRIGHT_YELLOW << "  +" << c.xpReward << " XP"
                << "  (" << c.quiz.size() << " quiz questions)"
                << (done ? BRIGHT_GREEN + string("  ✓ DONE") : "")
                << RESET << "\n\n";
        }
        cout << "  " << DIM << "[0] Back\n" << RESET;

        int choice = getIntInput(0, t.courses.size());
        if (choice == 0) return;

        showCourseDetail(t.courses[choice - 1], *currentStudent);
        checkAndUnlockAchievements();
    }

    void showCourseDetail(CourseResource& c, Student& s) {
        clearScreen();
        string typeColor = (c.type == "Video") ? BRIGHT_RED :
            (c.type == "Course") ? BRIGHT_BLUE : BRIGHT_YELLOW;

        printTitle("🎯  " + c.type + ": " + c.title, typeColor);
        cout << "\n";

        cout << typeColor << "  📌 Type    : " << RESET << BRIGHT_WHITE << c.type << "\n";
        cout << BRIGHT_YELLOW << "  💎 XP Reward: " << RESET << BRIGHT_WHITE << "+" << c.xpReward << " XP\n";
        cout << BRIGHT_CYAN << "  🧠 Quiz     : " << RESET << BRIGHT_WHITE << c.quiz.size() << " questions\n\n";

        printLine('-');
        cout << "\n" << BRIGHT_GREEN << BOLD << "  🔗 ACCESS THIS RESOURCE:\n\n" << RESET;
        cout << "  " << UNDERLINE << BRIGHT_CYAN << c.url << RESET << "\n\n";
        printLine('-');

        cout << "\n  " << BRIGHT_WHITE << "[1] ✅  I've watched/studied this — Take the Quiz!\n";
        cout << "  " << DIM << "[0] 🔙  Go Back\n" << RESET;

        int choice = getIntInput(0, 1);
        if (choice == 0) return;

        // Run Quiz
        int correct = QuizEngine::runQuiz(c.quiz, s);

        // Mark as completed if quiz passed (50%+)
        int total = c.quiz.size();
        bool passed = (total == 0) || (correct * 100 / max(total, 1) >= 50);

        if (passed && !s.hasCompleted(c.title)) {
            s.completeCourse(c.title, c.xpReward);
            printSuccess("Course completed! +" + to_string(c.xpReward) + " XP earned!");
        }
        else if (!passed) {
            printWarning("You need to score 50%+ to earn completion XP. Try again after reviewing!");
        }
        else {
            printInfo("You already completed this course.");
        }

        pressEnter();
    }

    void showAchievements() {
        clearScreen();
        printTitle("🏆  ACHIEVEMENTS  🏆", BRIGHT_YELLOW);
        cout << "\n";

        int unlocked = 0;
        for (auto& a : db.achievements) {
            bool done = find(currentStudent->getAchievements().begin(),
                currentStudent->getAchievements().end(), a.name) != currentStudent->getAchievements().end();
            if (done) unlocked++;

            cout << "  " << (done ? BRIGHT_YELLOW : DIM) << a.emoji << "  "
                << (done ? BRIGHT_WHITE : DIM) << left << setw(20) << a.name
                << RESET << DIM << a.description << "\n";
            if (done) cout << RESET << BRIGHT_GREEN << "     ✓ UNLOCKED!\n" << RESET;
            else cout << "\n";
            cout << "\n";
        }

        printLine('-');
        cout << "\n  " << BRIGHT_YELLOW << "Total Unlocked: " << BRIGHT_WHITE << unlocked
            << "/" << db.achievements.size() << RESET << "  ";
        printProgressBar(unlocked, db.achievements.size(), 30);
        cout << "\n\n";
        pressEnter();
    }

    void showSkillsAssessment() {
        clearScreen();
        printTitle("🧪  SKILLS ASSESSMENT  🧪", BRIGHT_RED);
        cout << "\n  " << BRIGHT_WHITE << "Answer these questions to discover your ideal career track!\n\n" << RESET;

        struct Question {
            string question;
            vector<pair<string, string>> options; // <option text, track>
        };

        vector<Question> questions = {
            {
                "What excites you most about Computer Science?",
                {
                    {"Building apps and websites that people use", "Software Development"},
                    {"Analyzing data to find patterns and insights", "Data Science"},
                    {"Protecting systems from hackers", "Cybersecurity"},
                    {"Creating intelligent systems and robots", "Artificial Intelligence"}
                }
            },
            {
                "Which subject do you enjoy most?",
                {
                    {"Software Engineering & Design Patterns", "Software Development"},
                    {"Statistics & Data Analysis", "Data Science"},
                    {"Computer Networks & Security", "Cybersecurity"},
                    {"Linear Algebra & Machine Learning", "Artificial Intelligence"}
                }
            },
            {
                "What type of problems do you like solving?",
                {
                    {"System design and clean code architecture", "Software Development"},
                    {"Finding insights hidden in large datasets", "Data Science"},
                    {"Finding vulnerabilities before attackers do", "Cybersecurity"},
                    {"Making machines learn and think like humans", "Artificial Intelligence"}
                }
            },
            {
                "Which company would you most like to work at?",
                {
                    {"Microsoft / Shopify / a startup", "Software Development"},
                    {"Netflix / Spotify / Airbnb", "Data Science"},
                    {"CrowdStrike / Palo Alto Networks / FBI Cyber", "Cybersecurity"},
                    {"OpenAI / Google DeepMind / Tesla AI", "Artificial Intelligence"}
                }
            }
        };

        map<string, int> scores;
        for (auto& t : db.tracks) scores[t.name] = 0;

        for (int i = 0; i < (int)questions.size(); i++) {
            cout << "\n" << BRIGHT_YELLOW << "  Q" << (i + 1) << ": " << questions[i].question << "\n\n" << RESET;
            for (int j = 0; j < (int)questions[i].options.size(); j++) {
                cout << "  " << BRIGHT_CYAN << "  [" << (j + 1) << "] " << RESET << questions[i].options[j].first << "\n";
            }
            int ans = getIntInput(1, questions[i].options.size());
            scores[questions[i].options[ans - 1].second]++;
        }

        // Find best match
        string bestTrack;
        int bestScore = -1;
        for (auto& p : scores) {
            if (p.second > bestScore) {
                bestScore = p.second;
                bestTrack = p.first;
            }
        }

        clearScreen();
        printTitle("📊  YOUR ASSESSMENT RESULTS  📊", BRIGHT_GREEN);
        cout << "\n  " << BRIGHT_WHITE << "Based on your answers:\n\n";

        for (auto& t : db.tracks) {
            cout << "  " << t.color << t.emoji << " " << left << setw(22) << t.name << RESET << "  ";
            printProgressBar(scores[t.name], 4, 20);
            cout << "\n\n";
        }

        printLine('-');
        CareerTrack* rec = db.findTrack(bestTrack);
        if (rec) {
            cout << "\n  " << BRIGHT_GREEN << BOLD << "  🎯 RECOMMENDED TRACK: " << rec->emoji << " " << rec->name << "\n\n" << RESET;
            cout << "  " << rec->color << rec->description << "\n\n" << RESET;
            cout << "  " << BRIGHT_YELLOW << "[1] Set this as my career track\n" << RESET;
            cout << "  " << DIM << "[0] Go back\n" << RESET;
            int c = getIntInput(0, 1);
            if (c == 1) {
                currentStudent->setTrack(bestTrack);
                checkAndUnlockAchievements();
                printSuccess("Career track set to: " + bestTrack + "!");
            }
        }
        pressEnter();
    }

public:
    SmartAcademicGuide() : currentStudent(nullptr), running(true) {}

    ~SmartAcademicGuide() {
        delete currentStudent;
    }

    void run() {
        splashScreen();
        Student s = createStudent();
        currentStudent = new Student(s);
        currentStudent->checkStreak();

        while (running) {
            showMainMenu();
            int choice = getIntInput(0, 6);

            switch (choice) {
            case 1: exploreSubjects();       break;
            case 2: showCareerTracks();       break;
            case 3: showLearningResources();  break;
            case 4:
                clearScreen();
                currentStudent->displayProfile();
                pressEnter();
                break;
            case 5: showAchievements();       break;
            case 6: showSkillsAssessment();   break;
            case 0:
                clearScreen();
                printLine();
                cout << BRIGHT_CYAN << BOLD;
                cout << "\n  🎓 Thank you for using Smart Academic Guide!\n";
                cout << "  Keep learning, keep growing. Your future starts today! 🚀\n\n" << RESET;
                cout << BRIGHT_YELLOW << "  Final Stats: Level " << currentStudent->getLevel()
                    << " | " << currentStudent->getXP() << " XP"
                    << " | " << currentStudent->getStreak() << " session streak\n\n" << RESET;
                printLine();
                running = false;
                break;
            }
        }
    }
};

// ============================================================
//  ENTRY POINT
// ============================================================
void old_main_logic() {
    // Enable ANSI on Windows
#ifdef _WIN32
#endif

    SmartAcademicGuide app;
    app.run();
}
#endif // LOGIC