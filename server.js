// server.js - HTTP/WebSocket bridge to C++ server
const express = require('express');
const cors = require('cors');
const net = require('net');
const path = require('path');

const app = express();
app.use(cors());
app.use(express.json({ limit: '10mb' }));
app.use(express.static('.'));

const CPP_SERVER_HOST = '127.0.0.1';
const CPP_SERVER_PORT = 5000;
const BRIDGE_PORT = 3000;

// Function to communicate with C++ server
function sendToCppServer(request) {
    return new Promise((resolve, reject) => {
        const client = new net.Socket();
        let responseData = '';
        
        // Set shorter timeout (10 seconds instead of 30)
        const timeout = setTimeout(() => {
            client.destroy();
            reject(new Error('C++ server timeout'));
        }, 10000); // 10 second timeout
        
        client.connect(CPP_SERVER_PORT, CPP_SERVER_HOST, () => {
            console.log(`Connected to C++ server, sending: ${request.substring(0, 50)}...`);
            client.write(request);
            // Signal end of request
            client.end();
        });
        
        client.on('data', (data) => {
            responseData += data.toString();
        });
        
        client.on('end', () => {
            clearTimeout(timeout);
            console.log(`Received from C++ server: ${responseData.substring(0, 100)}...`);
            resolve(responseData);
        });
        
        client.on('error', (err) => {
            clearTimeout(timeout);
            console.error('C++ server error:', err.message);
            reject(err);
        });
        
        // Set socket timeout
        client.setTimeout(5000, () => {
            client.destroy();
            reject(new Error('Socket timeout'));
        });
    });
}

// Helper function to parse C++ server responses
function parseCppResponse(response) {
    // Handle different response formats
    if (response.startsWith('SUCCESS:')) {
        return { success: true, message: response.substring(8).trim() };
    } else if (response.startsWith('ERROR:')) {
        return { success: false, message: response.substring(6).trim() };
    }
    return { success: true, data: response };
}

// API Endpoints

// Registration
app.post('/api/register', async (req, res) => {
    const { username, password, email } = req.body;
    
    if (!username || !password || !email) {
        return res.json({ success: false, message: 'All fields are required' });
    }
    
    try {
        const request = `REGISTER ${username} ${password} ${email}`;
        const response = await sendToCppServer(request);
        
        if (response.includes('SUCCESS')) {
            res.json({ 
                success: true, 
                message: 'Registration successful! You can now login.'
            });
        } else {
            res.json({ 
                success: false, 
                message: response.replace('ERROR:', '').trim()
            });
        }
    } catch (error) {
        console.error('Registration error:', error);
        res.json({ 
            success: false, 
            message: 'Could not connect to server. Please ensure C++ server is running on port 5000.'
        });
    }
});

// Login
app.post('/api/login', async (req, res) => {
    const { username, password } = req.body;
    
    if (!username || !password) {
        return res.json({ success: false, message: 'Username and password required' });
    }
    
    try {
        const request = `LOGIN ${username} ${password}`;
        const response = await sendToCppServer(request);
        
        if (response.includes('SUCCESS')) {
            // Get user profile to return full user data
            const profileRequest = `GET_PROFILE ${username}`;
            const profileResponse = await sendToCppServer(profileRequest);
            
            // Parse profile data
            const lines = profileResponse.split('\n');
            const user = {
                username: username,
                email: '',
                points: 0,
                solvedProblems: [],
                badges: []
            };
            
            lines.forEach(line => {
                if (line.includes('Email:')) user.email = line.split(':')[1].trim();
                if (line.includes('Points:')) user.points = parseInt(line.split(':')[1].trim()) || 0;
                if (line.includes('Badges:')) {
                    const badgesStr = line.split(':')[1].trim();
                    user.badges = badgesStr ? badgesStr.split(' ').filter(b => b) : [];
                }
            });
            
            res.json({
                success: true,
                user: user
            });
        } else {
            res.json({ 
                success: false, 
                message: response.replace('ERROR:', '').trim()
            });
        }
    } catch (error) {
        console.error('Login error:', error);
        res.json({ 
            success: false, 
            message: 'Could not connect to server'
        });
    }
});

// Get problems
app.get('/api/problems', async (req, res) => {
    const { difficulty = 'all', topic = 'all' } = req.query;
    
    try {
        let request;
        if (topic !== 'all') {
            request = `GET_PROBLEMS_BY_TOPIC ${topic}`;
        } else {
            request = `GET_PROBLEMS ${difficulty}`;
        }
        
        const response = await sendToCppServer(request);
        
        // Parse problems from response
        const problems = [];
        const lines = response.split('\n').filter(line => line.trim());
        
        lines.forEach(line => {
            const match = line.match(/ID:\s*(\d+)\s*\|\s*(.+?)\s*\|\s*Difficulty:\s*(\w+)\s*(?:\|\s*Topic:\s*(\w+))?\s*\|\s*Points:\s*(\d+)/);
            if (match) {
                problems.push({
                    id: parseInt(match[1]),
                    title: match[2].trim(),
                    difficulty: match[3],
                    topic: match[4] || 'general',
                    points: parseInt(match[5]),
                    description: `Solve this ${match[3]} problem to earn ${match[5]} points`
                });
            }
        });
        
        res.json({ success: true, problems });
    } catch (error) {
        console.error('Get problems error:', error);
        res.json({ success: false, message: 'Could not fetch problems' });
    }
});

// Get single problem
app.get('/api/problem/:id', async (req, res) => {
    const { id } = req.params;
    
    try {
        const request = `GET_PROBLEM ${id}`;
        const response = await sendToCppServer(request);
        
        if (response.includes('ERROR')) {
            return res.json({ success: false, message: 'Problem not found' });
        }
        
        // Parse problem details
        const lines = response.split('\n');
        const problem = {
            id: parseInt(id),
            title: '',
            difficulty: '',
            topic: '',
            points: 0,
            description: '',
            testCases: []
        };
        
        let inDescription = false;
        let inTestCases = false;
        let descriptionText = '';
        
        lines.forEach(line => {
            if (line.startsWith('ID:')) problem.id = parseInt(line.split(':')[1].trim());
            else if (line.startsWith('Title:')) problem.title = line.split(':')[1].trim();
            else if (line.startsWith('Difficulty:')) problem.difficulty = line.split(':')[1].trim();
            else if (line.startsWith('Topic:')) problem.topic = line.split(':')[1].trim();
            else if (line.startsWith('Points:')) problem.points = parseInt(line.split(':')[1].trim());
            else if (line.startsWith('Description:')) {
                inDescription = true;
                inTestCases = false;
            }
            else if (line.includes('Sample Test Cases:')) {
                inDescription = false;
                inTestCases = true;
                problem.description = descriptionText.trim();
            }
            else if (line.includes('Total Test Cases:')) {
                inTestCases = false;
            }
            else if (inDescription) {
                descriptionText += line + '\n';
            }
            else if (inTestCases && line.trim()) {
                if (line.includes('Input:')) {
                    const input = line.split('Input:')[1].trim();
                    problem.testCases.push({ input, output: '' });
                } else if (line.includes('Output:') && problem.testCases.length > 0) {
                    problem.testCases[problem.testCases.length - 1].output = line.split('Output:')[1].trim();
                }
            }
        });
        
        res.json({ success: true, problem });
    } catch (error) {
        console.error('Get problem error:', error);
        res.json({ success: false, message: 'Could not fetch problem details' });
    }
});

// Submit solution
app.post('/api/submit', async (req, res) => {
    const { username, problemId, code } = req.body;
    
    if (!username || !problemId || !code) {
        return res.json({ success: false, message: 'Missing required fields' });
    }
    
    try {
        const request = `SUBMIT ${username} ${problemId}\n${code}`;
        const response = await sendToCppServer(request);
        
        // Parse submission result
        const lines = response.split('\n');
        const result = {
            status: 'failed',
            score: 0,
            points: 0,
            message: ''
        };
        
        lines.forEach(line => {
            if (line.startsWith('Status:')) result.status = line.split(':')[1].trim();
            if (line.startsWith('Score:')) result.score = parseInt(line.split(':')[1].split('/')[0].trim());
            if (line.startsWith('Points earned:')) result.points = parseInt(line.split(':')[1].trim());
            if (line.startsWith('Test Results:')) result.message = line.split(':')[1].trim();
        });
        
        res.json({ success: true, result });
    } catch (error) {
        console.error('Submit error:', error);
        res.json({ success: false, message: 'Submission failed' });
    }
});

// Get user profile
app.get('/api/profile/:username', async (req, res) => {
    const { username } = req.params;
    
    try {
        const request = `GET_PROFILE ${username}`;
        const response = await sendToCppServer(request);
        
        if (response.includes('ERROR')) {
            return res.json({ success: false, message: 'User not found' });
        }
        
        // Get user submissions
        const submissionsRequest = `GET_USER_SUBMISSIONS ${username}`;
        const submissionsResponse = await sendToCppServer(submissionsRequest);
        
        // Parse profile
        const lines = response.split('\n');
        const profile = {
            username: username,
            email: '',
            points: 0,
            solvedProblems: [],
            badges: [],
            totalSolved: 0,
            submissions: []
        };
        
        lines.forEach(line => {
            if (line.includes('Email:')) profile.email = line.split(':')[1].trim();
            if (line.includes('Points:')) profile.points = parseInt(line.split(':')[1].trim()) || 0;
            if (line.includes('Problems Solved:')) profile.totalSolved = parseInt(line.split(':')[1].trim()) || 0;
            if (line.includes('Badges:')) {
                const badgesStr = line.split(':')[1].trim();
                profile.badges = badgesStr ? badgesStr.split(' ').filter(b => b) : [];
            }
            if (line.includes('Solved Problems:')) {
                const problemsStr = line.split(':')[1].trim();
                if (problemsStr) {
                    profile.solvedProblems = problemsStr.split(',').map(p => {
                        const id = parseInt(p.trim());
                        return { id, title: `Problem ${id}` };
                    }).filter(p => !isNaN(p.id));
                }
            }
        });
        
        // Parse submissions
        const subLines = submissionsResponse.split('\n').filter(l => l.includes('|'));
        profile.submissions = subLines.slice(0, 10).map(line => {
            const parts = line.split('|');
            if (parts.length >= 4) {
                return {
                    problemId: parseInt(parts[1].trim()),
                    score: parseInt(parts[2].trim()),
                    status: parts[3].trim(),
                    timestamp: Date.now() / 1000
                };
            }
            return null;
        }).filter(s => s !== null);
        
        res.json({ success: true, profile });
    } catch (error) {
        console.error('Profile error:', error);
        res.json({ success: false, message: 'Could not fetch profile' });
    }
});

// Get leaderboard
app.get('/api/leaderboard', async (req, res) => {
    try {
        const request = 'GET_LEADERBOARD';
        const response = await sendToCppServer(request);
        
        // Parse leaderboard
        const leaderboard = [];
        const lines = response.split('\n').filter(line => 
            line.includes('.') && !line.includes('=') && !line.includes('LEADERBOARD')
        );
        
        lines.forEach(line => {
            const match = line.match(/(\d+)\.\s+(\w+)\s+(\d+)\s+(\d+)/);
            if (match) {
                leaderboard.push({
                    rank: parseInt(match[1]),
                    username: match[2],
                    points: parseInt(match[3]),
                    solved: parseInt(match[4]),
                    badges: 0
                });
            }
        });
        
        res.json({ success: true, leaderboard });
    } catch (error) {
        console.error('Leaderboard error:', error);
        res.json({ success: false, message: 'Could not fetch leaderboard' });
    }
});

// Get study materials
app.get('/api/materials', async (req, res) => {
    const { topic = 'all' } = req.query;
    
    try {
        const request = `GET_STUDY_MATERIALS ${topic}`;
        const response = await sendToCppServer(request);
        
        // Parse materials
        const materials = [];
        const lines = response.split('\n').filter(line => line.trim() && line.includes('ID:'));
        
        lines.forEach(line => {
            const idMatch = line.match(/ID:\s*(\d+)/);
            const titleMatch = line.match(/Title:\s*([^|]+)/);
            const topicMatch = line.match(/Topic:\s*(\w+)/);
            const diffMatch = line.match(/Difficulty:\s*(\w+)/);
            const descMatch = line.match(/Description:\s*([^|]+)/);
            const relatedMatch = line.match(/Related Problems:\s*(.+)/);
            
            if (idMatch && titleMatch) {
                materials.push({
                    id: parseInt(idMatch[1]),
                    title: titleMatch[1].trim(),
                    topic: topicMatch ? topicMatch[1] : 'general',
                    difficulty: diffMatch ? diffMatch[1] : 'beginner',
                    description: descMatch ? descMatch[1].trim() : '',
                    relatedProblems: relatedMatch ? relatedMatch[1].trim().split(',').map(p => p.trim()) : [],
                    pdfFilePath: `materials/${topicMatch ? topicMatch[1] : 'general'}.pdf`
                });
            }
        });
        
        res.json({ success: true, materials });
    } catch (error) {
        console.error('Materials error:', error);
        res.json({ success: false, message: 'Could not fetch materials' });
    }
});

// Get problem topics
app.get('/api/problems/topics', async (req, res) => {
    try {
        const request = 'GET_PROBLEM_TOPICS';
        const response = await sendToCppServer(request);
        
        const topicsMatch = response.match(/Available problem topics:\s*(.+)/);
        const topics = topicsMatch ? topicsMatch[1].split(',').map(t => t.trim()) : [];
        
        res.json({ success: true, topics });
    } catch (error) {
        console.error('Topics error:', error);
        res.json({ success: true, topics: ['mathematics', 'algorithms', 'strings', 'arrays'] });
    }
});

// Get study topics
app.get('/api/materials/topics', async (req, res) => {
    try {
        const request = 'GET_TOPICS';
        const response = await sendToCppServer(request);
        
        const topicsMatch = response.match(/Available topics:\s*(.+)/);
        const topics = topicsMatch ? topicsMatch[1].split(',').map(t => t.trim()) : [];
        
        res.json({ success: true, topics });
    } catch (error) {
        console.error('Study topics error:', error);
        res.json({ success: true, topics: ['basics', 'functions', 'arrays', 'algorithms'] });
    }
});

// Health check
app.get('/api/health', async (req, res) => {
    try {
        const client = new net.Socket();
        client.setTimeout(2000);
        
        client.connect(CPP_SERVER_PORT, CPP_SERVER_HOST, () => {
            client.destroy();
            res.json({ 
                success: true, 
                message: 'Bridge server running',
                cppServer: 'Connected'
            });
        });
        
        client.on('error', () => {
            res.json({ 
                success: false, 
                message: 'Bridge server running but C++ server not available',
                cppServer: 'Disconnected',
                hint: 'Start C++ server with: ./server'
            });
        });
    } catch (error) {
        res.json({ 
            success: false, 
            message: 'Error checking server status'
        });
    }
});

// Serve static files
app.use('/materials', express.static(path.join(__dirname, 'materials')));

// Start server
app.listen(BRIDGE_PORT, () => {
    console.log(`=============================================`);
    console.log(`Bridge Server running on http://localhost:${BRIDGE_PORT}`);
    console.log(`Connecting to C++ server at ${CPP_SERVER_HOST}:${CPP_SERVER_PORT}`);
    console.log(`=============================================`);
    console.log(`\nMake sure your C++ server is running:`);
    console.log(`  1. Compile: g++ server.cpp -o server -std=c++11 -pthread`);
    console.log(`  2. Run: ./server`);
    console.log(`=============================================`);
    console.log(`\nOpen http://localhost:${BRIDGE_PORT} in your browser`);
    console.log(`=============================================`);
});