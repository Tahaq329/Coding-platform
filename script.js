// Global state
let currentUser = null;
const API_BASE_URL = 'http://localhost:3000/api';

// DOM Elements
const sections = document.querySelectorAll('.content-section');
const userMenu = document.getElementById('userMenu');

// Initialize the application
document.addEventListener('DOMContentLoaded', () => {
    // Check if user is already logged in
    const savedUser = localStorage.getItem('currentUser');
    if (savedUser) {
        currentUser = JSON.parse(savedUser);
        updateUserMenu();
        loadUserProfile();
    }
    
    // Load initial data
    loadProblems();
    loadStudyMaterials();
    loadLeaderboard();
    loadProblemTopics();
    loadStudyTopics();
});

// Navigation
function showSection(sectionId) {
    sections.forEach(section => {
        section.classList.remove('active');
    });
    
    const targetSection = document.getElementById(sectionId);
    if (targetSection) {
        targetSection.classList.add('active');
        
        // Update navigation links
        document.querySelectorAll('.nav-links a').forEach(link => {
            link.classList.remove('active');
        });
        
        // Load section-specific data
        if (sectionId === 'profile' && currentUser) {
            loadUserProfile();
        }
    }
}

// Authentication
function showAuthTab(tab) {
    const loginForm = document.getElementById('loginForm');
    const registerForm = document.getElementById('registerForm');
    const tabs = document.querySelectorAll('.auth-tab');
    
    tabs.forEach(t => t.classList.remove('active'));
    
    if (tab === 'login') {
        loginForm.classList.add('active');
        registerForm.classList.remove('active');
        tabs[0].classList.add('active');
    } else {
        loginForm.classList.remove('active');
        registerForm.classList.add('active');
        tabs[1].classList.add('active');
    }
}

async function loginUser() {
    const username = document.getElementById('loginUsername').value;
    const password = document.getElementById('loginPassword').value;
    
    if (!username || !password) {
        showNotification('Please fill in all fields', 'error');
        return;
    }
    
    showLoading(true);
    
    try {
        const response = await fetch(`${API_BASE_URL}/login`, {
            method: 'POST',
            headers: {
                'Content-Type': 'application/json',
            },
            body: JSON.stringify({ username, password })
        });
        
        const data = await response.json();
        
        if (data.success) {
            currentUser = data.user;
            localStorage.setItem('currentUser', JSON.stringify(currentUser));
            updateUserMenu();
            showSection('dashboard');
            showNotification('Login successful!', 'success');
            
            // Reload data that depends on user
            loadProblems();
            loadLeaderboard();
        } else {
            showNotification(data.message || 'Login failed', 'error');
        }
    } catch (error) {
        console.error('Login error:', error);
        showNotification('Connection error. Please make sure the server is running.', 'error');
    } finally {
        showLoading(false);
    }
}

async function registerUser() {
    const username = document.getElementById('regUsername').value;
    const email = document.getElementById('regEmail').value;
    const password = document.getElementById('regPassword').value;
    const confirmPassword = document.getElementById('regConfirmPassword').value;
    
    if (!username || !email || !password || !confirmPassword) {
        showNotification('Please fill in all fields', 'error');
        return;
    }
    
    if (password !== confirmPassword) {
        showNotification('Passwords do not match', 'error');
        return;
    }
    
    showLoading(true);
    
    try {
        const response = await fetch(`${API_BASE_URL}/register`, {
            method: 'POST',
            headers: {
                'Content-Type': 'application/json',
            },
            body: JSON.stringify({ username, password, email })
        });
        
        const data = await response.json();
        
        if (data.success) {
            showNotification('Registration successful! Please login.', 'success');
            showAuthTab('login');
            
            // Clear form
            document.getElementById('regUsername').value = '';
            document.getElementById('regEmail').value = '';
            document.getElementById('regPassword').value = '';
            document.getElementById('regConfirmPassword').value = '';
        } else {
            showNotification(data.message || 'Registration failed', 'error');
        }
    } catch (error) {
        console.error('Registration error:', error);
        showNotification('Connection error. Please try again.', 'error');
    } finally {
        showLoading(false);
    }
}

function logoutUser() {
    currentUser = null;
    localStorage.removeItem('currentUser');
    updateUserMenu();
    showSection('login');
    showNotification('Logged out successfully', 'success');
}

function updateUserMenu() {
    if (currentUser) {
        userMenu.innerHTML = `
            <div class="user-dropdown">
                <button class="btn-user">
                    <i class="fas fa-user"></i> ${currentUser.username}
                </button>
                <div class="dropdown-content">
                    <a href="#" onclick="showSection('profile')">
                        <i class="fas fa-user-circle"></i> Profile
                    </a>
                    <a href="#" onclick="logoutUser()">
                        <i class="fas fa-sign-out-alt"></i> Logout
                    </a>
                </div>
            </div>
        `;
    } else {
        userMenu.innerHTML = `
            <button class="btn-login" onclick="showSection('login')">
                <i class="fas fa-sign-in-alt"></i> Login
            </button>
        `;
    }
}

// Problems
async function loadProblems() {
    const difficulty = document.getElementById('difficultyFilter')?.value || 'all';
    const topic = document.getElementById('topicFilter')?.value || 'all';
    const search = document.getElementById('searchProblem')?.value.toLowerCase() || '';
    
    showLoading(true);
    
    try {
        const response = await fetch(`${API_BASE_URL}/problems?difficulty=${difficulty}&topic=${topic}`);
        const data = await response.json();
        
        if (data.success) {
            let filteredProblems = data.problems;
            
            // Apply search filter
            if (search) {
                filteredProblems = filteredProblems.filter(problem => 
                    problem.title.toLowerCase().includes(search) || 
                    problem.description.toLowerCase().includes(search)
                );
            }
            
            // Mark solved problems
            if (currentUser) {
                filteredProblems = filteredProblems.map(problem => ({
                    ...problem,
                    solved: currentUser.solvedProblems?.some(sp => sp.id === problem.id) || false
                }));
            }
            
            renderProblems(filteredProblems);
            updateTotalProblemsCount(data.problems.length);
        } else {
            showNotification('Error loading problems', 'error');
        }
    } catch (error) {
        console.error('Error loading problems:', error);
        showNotification('Error loading problems. Make sure server is running.', 'error');
    } finally {
        showLoading(false);
    }
}

function renderProblems(problems) {
    const grid = document.getElementById('problemsGrid');
    
    if (!problems || problems.length === 0) {
        grid.innerHTML = `
            <div class="no-problems">
                <i class="fas fa-search"></i>
                <h3>No problems found</h3>
                <p>Try adjusting your filters</p>
            </div>
        `;
        return;
    }
    
    grid.innerHTML = problems.map(problem => `
        <div class="problem-card" onclick="openProblemModal(${problem.id})">
            <div class="problem-header">
                <h3 class="problem-title">${problem.title}</h3>
                <span class="difficulty-badge ${problem.difficulty}">
                    ${problem.difficulty.charAt(0).toUpperCase() + problem.difficulty.slice(1)}
                </span>
            </div>
            <div class="problem-meta">
                <span><i class="fas fa-book"></i> ${problem.topic || 'General'}</span>
                <span><i class="fas fa-star"></i> ${problem.points || 10} points</span>
            </div>
            <p class="problem-description">${truncateText(problem.description, 100)}</p>
            <div class="problem-footer">
                <span class="points-badge">${problem.points || 10} Points</span>
                ${problem.solved ? 
                    '<span class="solved-badge"><i class="fas fa-check-circle"></i> Solved</span>' : 
                    '<button class="btn-solve">Solve Problem</button>'
                }
            </div>
        </div>
    `).join('');
}

async function loadProblemTopics() {
    try {
        const response = await fetch(`${API_BASE_URL}/problems/topics`);
        const data = await response.json();
        
        if (data.success && data.topics) {
            const filter = document.getElementById('topicFilter');
            if (filter) {
                filter.innerHTML = '<option value="all">All Topics</option>';
                data.topics.forEach(topic => {
                    const option = document.createElement('option');
                    option.value = topic;
                    option.textContent = topic.charAt(0).toUpperCase() + topic.slice(1);
                    filter.appendChild(option);
                });
            }
        }
    } catch (error) {
        console.error('Error loading problem topics:', error);
    }
}

// Problem Modal
let currentProblem = null;

async function openProblemModal(problemId) {
    showLoading(true);
    
    try {
        const response = await fetch(`${API_BASE_URL}/problem/${problemId}`);
        const data = await response.json();
        
        if (data.success && data.problem) {
            currentProblem = data.problem;
            
            document.getElementById('modalTitle').textContent = currentProblem.title;
            document.getElementById('problemDesc').innerHTML = `
                <div class="problem-difficulty">
                    <span class="difficulty-badge ${currentProblem.difficulty}">
                        ${currentProblem.difficulty.charAt(0).toUpperCase() + currentProblem.difficulty.slice(1)}
                    </span>
                    <span class="points-badge">${currentProblem.points} points</span>
                    <span class="topic-badge">${currentProblem.topic}</span>
                </div>
                <div class="problem-description-full">
                    ${formatProblemDescription(currentProblem.description)}
                </div>
                ${currentProblem.testCases && currentProblem.testCases.length > 0 ? `
                <div class="problem-examples">
                    <h4>Test Cases:</h4>
                    ${currentProblem.testCases.slice(0, 3).map((tc, i) => `
                        <div class="test-case">
                            <h5>Test Case ${i + 1}:</h5>
                            <pre>Input: ${tc.input}</pre>
                            <pre>Expected Output: ${tc.output}</pre>
                        </div>
                    `).join('')}
                    ${currentProblem.testCases.length > 3 ? 
                        `<p>... and ${currentProblem.testCases.length - 3} more test cases</p>` : ''}
                </div>` : ''}
            `;
            
            document.getElementById('codeEditor').value = 
`#include <iostream>
using namespace std;

int main() {
    // Your code here
    return 0;
}`;
            
            document.getElementById('problemModal').style.display = 'block';
        } else {
            showNotification('Problem not found', 'error');
        }
    } catch (error) {
        console.error('Error loading problem:', error);
        showNotification('Error loading problem details', 'error');
    } finally {
        showLoading(false);
    }
}

function closeModal() {
    document.getElementById('problemModal').style.display = 'none';
    currentProblem = null;
}

async function submitSolution() {
    if (!currentUser) {
        showNotification('Please login to submit solutions', 'error');
        showSection('login');
        return;
    }
    
    if (!currentProblem) {
        showNotification('No problem selected', 'error');
        return;
    }
    
    const code = document.getElementById('codeEditor').value;
    if (!code.trim()) {
        showNotification('Please write some code first', 'error');
        return;
    }
    
    showLoading(true);
    
    try {
        const response = await fetch(`${API_BASE_URL}/submit`, {
            method: 'POST',
            headers: {
                'Content-Type': 'application/json',
            },
            body: JSON.stringify({
                username: currentUser.username,
                problemId: currentProblem.id,
                code: code
            })
        });
        
        const data = await response.json();
        
        if (data.success) {
            showNotification(`Solution ${data.result.status}! Score: ${data.result.score}/100`, 
                           data.result.status === 'accepted' ? 'success' : 'error');
            
            if (data.result.status === 'accepted') {
                // Update local user data
                currentUser.points += data.result.points;
                if (!currentUser.solvedProblems.some(sp => sp.id === currentProblem.id)) {
                    currentUser.solvedProblems.push({
                        id: currentProblem.id,
                        title: currentProblem.title
                    });
                }
                localStorage.setItem('currentUser', JSON.stringify(currentUser));
                
                // Update UI
                updateUserMenu();
                closeModal();
                loadProblems(); // Refresh problems list
                loadLeaderboard(); // Refresh leaderboard
                loadUserProfile(); // Refresh profile
            }
        } else {
            showNotification('Submission failed: ' + data.message, 'error');
        }
    } catch (error) {
        console.error('Submission error:', error);
        showNotification('Submission failed. Check server connection.', 'error');
    } finally {
        showLoading(false);
    }
}

// Study Materials
async function loadStudyMaterials() {
    const topic = document.getElementById('studyTopicFilter')?.value || 'all';
    
    showLoading(true);
    
    try {
        const response = await fetch(`${API_BASE_URL}/materials`);
        const data = await response.json();
        
        if (data.success) {
            let filteredMaterials = data.materials;
            
            if (topic !== 'all') {
                filteredMaterials = filteredMaterials.filter(m => m.topic === topic);
            }
            
            renderStudyMaterials(filteredMaterials);
        } else {
            showNotification('Error loading study materials', 'error');
        }
    } catch (error) {
        console.error('Error loading materials:', error);
        showNotification('Error loading study materials', 'error');
    } finally {
        showLoading(false);
    }
}

async function loadStudyTopics() {
    try {
        const response = await fetch(`${API_BASE_URL}/materials/topics`);
        const data = await response.json();
        
        if (data.success && data.topics) {
            const filter = document.getElementById('studyTopicFilter');
            if (filter) {
                filter.innerHTML = '<option value="all">All Topics</option>';
                data.topics.forEach(topic => {
                    const option = document.createElement('option');
                    option.value = topic;
                    option.textContent = topic.charAt(0).toUpperCase() + topic.slice(1);
                    filter.appendChild(option);
                });
            }
        }
    } catch (error) {
        console.error('Error loading study topics:', error);
    }
}

function renderStudyMaterials(materials) {
    const grid = document.getElementById('materialsGrid');
    
    if (!materials || materials.length === 0) {
        grid.innerHTML = `
            <div class="no-materials">
                <i class="fas fa-book"></i>
                <h3>No study materials found</h3>
            </div>
        `;
        return;
    }
    
    grid.innerHTML = materials.map(material => `
        <div class="material-card">
            <div class="material-header">
                <h3 class="material-title">${material.title}</h3>
                <span class="material-topic">${material.topic}</span>
            </div>
            <div class="material-difficulty">
                <span class="difficulty-badge ${material.difficulty === 'advanced' ? 'hard' : 
                                               material.difficulty === 'intermediate' ? 'medium' : 'easy'}">
                    ${material.difficulty.charAt(0).toUpperCase() + material.difficulty.slice(1)}
                </span>
            </div>
            <p class="material-description">${material.description}</p>
            <div class="material-footer">
                ${material.relatedProblems && material.relatedProblems.length > 0 ? 
                    `<p><i class="fas fa-link"></i> Related Problems: ${material.relatedProblems.join(', ')}</p>` : ''}
                <button class="btn-open-pdf" onclick="openStudyMaterial(${material.id}, '${material.pdfFilePath}')">
                    <i class="fas fa-file-pdf"></i> Open PDF
                </button>
            </div>
        </div>
    `).join('');
}

function openStudyMaterial(materialId, pdfFilePath) {
    if (pdfFilePath) {
        // Extract filename from path
        const filename = pdfFilePath.split('/').pop();
        window.open(`/materials/${filename}`, '_blank');
    } else {
        showNotification('PDF not available', 'error');
    }
}

// User Profile
async function loadUserProfile() {
    if (!currentUser) {
        showSection('login');
        return;
    }
    
    showLoading(true);
    
    try {
        const response = await fetch(`${API_BASE_URL}/profile/${currentUser.username}`);
        const data = await response.json();
        
        if (data.success && data.profile) {
            const profile = data.profile;
            
            // Update profile info
            document.getElementById('profileUsername').textContent = profile.username;
            document.getElementById('profileEmail').textContent = profile.email;
            document.getElementById('profilePoints').textContent = profile.points;
            document.getElementById('profileSolved').textContent = profile.totalSolved;
            
            // Load badges
            loadBadges(profile.badges);
            
            // Load solved problems
            loadSolvedProblems(profile.solvedProblems);
            
            // Load submissions
            loadSubmissions(profile.submissions);
            
            // Update rank
            updateUserRank(profile.username, profile.points);
        } else {
            showNotification('Error loading profile', 'error');
        }
    } catch (error) {
        console.error('Error loading profile:', error);
        showNotification('Error loading profile', 'error');
    } finally {
        showLoading(false);
    }
}

async function updateUserRank(username, points) {
    try {
        const response = await fetch(`${API_BASE_URL}/leaderboard`);
        const data = await response.json();
        
        if (data.success) {
            const userRank = data.leaderboard.findIndex(user => user.username === username) + 1;
            document.getElementById('profileRank').textContent = userRank > 0 ? `#${userRank}` : '#-';
        }
    } catch (error) {
        console.error('Error updating rank:', error);
    }
}

function loadBadges(badges) {
    const container = document.getElementById('badgesContainer');
    
    if (!badges || badges.length === 0) {
        container.innerHTML = '<p>No badges earned yet.</p>';
        return;
    }
    
    container.innerHTML = badges.map(badge => 
        `<span class="badge">${badge}</span>`
    ).join('');
}

function loadSolvedProblems(solvedProblems) {
    const container = document.getElementById('solvedProblems');
    
    if (!solvedProblems || solvedProblems.length === 0) {
        container.innerHTML = '<p>No problems solved yet.</p>';
        return;
    }
    
    container.innerHTML = solvedProblems.map(problem => 
        `<span class="solved-problem" onclick="openProblemModal(${problem.id})">${problem.id}. ${problem.title}</span>`
    ).join('');
}

function loadSubmissions(submissions) {
    const tableBody = document.querySelector('#submissionsTable tbody');
    
    if (!submissions || submissions.length === 0) {
        tableBody.innerHTML = '<tr><td colspan="4">No submissions yet</td></tr>';
        return;
    }
    
    tableBody.innerHTML = submissions.map(sub => `
        <tr>
            <td>Problem ${sub.problemId}</td>
            <td class="status-${sub.status}">${sub.status === 'accepted' ? 'Accepted' : 'Failed'}</td>
            <td>${sub.score}</td>
            <td>${formatDate(sub.timestamp)}</td>
        </tr>
    `).join('');
}

// Leaderboard
async function loadLeaderboard() {
    showLoading(true);
    
    try {
        const response = await fetch(`${API_BASE_URL}/leaderboard`);
        const data = await response.json();
        
        if (data.success) {
            renderLeaderboard(data.leaderboard);
        } else {
            showNotification('Error loading leaderboard', 'error');
        }
    } catch (error) {
        console.error('Error loading leaderboard:', error);
        showNotification('Error loading leaderboard', 'error');
    } finally {
        showLoading(false);
    }
}

function renderLeaderboard(leaderboard) {
    // Update top three
    const topThree = document.querySelector('.top-three');
    if (topThree) {
        topThree.innerHTML = leaderboard.slice(0, 3).map((user, index) => `
            <div class="top-user">
                <div class="rank">${index + 1}</div>
                <div class="username">${user.username}</div>
                <div class="points">${user.points} pts</div>
                <div class="solved">${user.solved} solved</div>
            </div>
        `).join('');
    }
    
    // Update leaderboard table
    const tableBody = document.getElementById('leaderboardBody');
    if (tableBody) {
        tableBody.innerHTML = leaderboard.map((user, index) => `
            <tr ${user.username === currentUser?.username ? 'class="current-user"' : ''}>
                <td class="rank-cell">${index + 1}</td>
                <td><strong>${user.username}</strong></td>
                <td>${user.points}</td>
                <td>${user.solved}</td>
                <td>${'★'.repeat(Math.min(user.badges, 5))}</td>
            </tr>
        `).join('');
    }
}

// Helper Functions
function truncateText(text, maxLength) {
    if (!text) return '';
    if (text.length <= maxLength) return text;
    return text.substring(0, maxLength) + '...';
}

function formatProblemDescription(description) {
    if (!description) return '';
    return description.replace(/\n/g, '<br>').replace(/_{3,}/g, '<br><br>');
}

function formatDate(timestamp) {
    if (!timestamp) return 'Unknown';
    const date = new Date(timestamp * 1000);
    return date.toLocaleDateString();
}

function updateTotalProblemsCount(count) {
    const element = document.getElementById('totalProblems');
    if (element) {
        element.textContent = count + '+';
    }
}

function showNotification(message, type = 'success') {
    const notification = document.getElementById('notification');
    notification.textContent = message;
    notification.className = `notification ${type}`;
    notification.style.display = 'block';
    
    setTimeout(() => {
        notification.style.display = 'none';
    }, 3000);
}

function showLoading(show) {
    const overlay = document.getElementById('loadingOverlay');
    overlay.style.display = show ? 'flex' : 'none';
}

// Close modal when clicking outside
window.onclick = function(event) {
    const modal = document.getElementById('problemModal');
    if (event.target === modal) {
        closeModal();
    }
};

// Close modal with Escape key
document.onkeydown = function(event) {
    if (event.key === 'Escape') {
        closeModal();
    }
};