const express = require('express');
const http = require('http');
const { Server } = require('socket.io');
const cors = require('cors');
const axios = require('axios');

const app = express();
const server = http.createServer(app);
const io = new Server(server, {
  cors: {
    origin: "*",
    methods: ["GET", "POST"]
  }
});

app.use(cors());
app.use(express.json());
app.use(express.static('public'));

// In-memory store for tornado data (in production, use a database)
let tornadoes = [];
let simulationInterval = null;

// Mock tornado data generator for demonstration
function generateMockTornado() {
  const efScales = ['EF0', 'EF1', 'EF2', 'EF3', 'EF4', 'EF5'];
  const locations = [
    { lat: 35.4676, lon: -97.5164, name: "Oklahoma City, OK" },
    { lat: 32.7767, lon: -96.7970, name: "Dallas, TX" },
    { lat: 39.7392, lon: -104.9903, name: "Denver, CO" },
    { lat: 41.8781, lon: -87.6298, name: "Chicago, IL" },
    { lat: 29.7604, lon: -95.3698, name: "Houston, TX" }
  ];
  
  const location = locations[Math.floor(Math.random() * locations.length)];
  const efScale = efScales[Math.floor(Math.random() * efScales.length)];
  const speed = Math.floor(Math.random() * 60) + 20; // mph
  const direction = Math.floor(Math.random() * 360); // degrees
  const width = Math.floor(Math.random() * 2000) + 100; // yards
  const dissipationTime = Math.floor(Math.random() * 60) + 10; // minutes
  
  return {
    id: `tornado-${Date.now()}-${Math.random().toString(36).substr(2, 9)}`,
    location: location.name,
    coordinates: { lat: location.lat, lon: location.lon },
    efScale: efScale,
    speed: speed,
    direction: direction,
    width: width,
    dissipationTime: dissipationTime,
    detectedAt: new Date().toISOString(),
    escapeRoutes: generateEscapeRoutes(location.lat, location.lon, direction),
    status: 'active'
  };
}

function generateEscapeRoutes(lat, lon, direction) {
  // Generate mock escape routes perpendicular to tornado direction
  const perpDirection1 = (direction + 90) % 360;
  const perpDirection2 = (direction + 270) % 360;
  
  return [
    {
      route: `Head ${getCardinalDirection(perpDirection1)} for 5 miles`,
      distance: '5 miles',
      safety: 'High'
    },
    {
      route: `Head ${getCardinalDirection(perpDirection2)} for 3 miles to nearest shelter`,
      distance: '3 miles',
      safety: 'Medium'
    },
    {
      route: 'Seek underground shelter or interior room on lowest floor',
      distance: 'Immediate',
      safety: 'Highest'
    }
  ];
}

function getCardinalDirection(degrees) {
  const directions = ['N', 'NE', 'E', 'SE', 'S', 'SW', 'W', 'NW'];
  const index = Math.round(degrees / 45) % 8;
  return directions[index];
}

// Simulation: Generate new tornadoes periodically
function startSimulation() {
  if (simulationInterval) return;
  
  simulationInterval = setInterval(() => {
    // 30% chance to generate a new tornado every 10 seconds
    if (Math.random() < 0.3) {
      const newTornado = generateMockTornado();
      tornadoes.push(newTornado);
      io.emit('tornado-detected', newTornado);
      console.log(`New tornado detected: ${newTornado.location} (${newTornado.efScale})`);
    }
    
    // Update existing tornadoes
    tornadoes = tornadoes.filter(tornado => {
      tornado.dissipationTime -= 0.167; // Decrease by ~10 seconds
      
      if (tornado.dissipationTime <= 0) {
        tornado.status = 'dissipated';
        io.emit('tornado-dissipated', tornado);
        console.log(`Tornado dissipated: ${tornado.location}`);
        return false; // Remove from active list
      }
      
      // Update position slightly
      const latChange = (Math.random() - 0.5) * 0.01;
      const lonChange = (Math.random() - 0.5) * 0.01;
      tornado.coordinates.lat += latChange;
      tornado.coordinates.lon += lonChange;
      
      return true;
    });
    
    // Broadcast updates
    io.emit('tornado-update', tornadoes);
  }, 10000);
  
  console.log('Tornado simulation started');
}

// API Routes
app.get('/api/tornadoes', (req, res) => {
  res.json(tornadoes);
});

app.get('/api/tornadoes/:id', (req, res) => {
  const tornado = tornadoes.find(t => t.id === req.params.id);
  if (!tornado) {
    return res.status(404).json({ error: 'Tornado not found' });
  }
  res.json(tornado);
});

app.post('/api/tornadoes/report', (req, res) => {
  const { location, coordinates, efScale, speed, direction, width } = req.body;
  
  if (!location || !coordinates || !efScale) {
    return res.status(400).json({ error: 'Missing required fields' });
  }
  
  const newTornado = {
    id: `tornado-${Date.now()}-${Math.random().toString(36).substr(2, 9)}`,
    location,
    coordinates,
    efScale,
    speed: speed || 0,
    direction: direction || 0,
    width: width || 0,
    dissipationTime: 60,
    detectedAt: new Date().toISOString(),
    escapeRoutes: generateEscapeRoutes(coordinates.lat, coordinates.lon, direction || 0),
    status: 'active'
  };
  
  tornadoes.push(newTornado);
  io.emit('tornado-detected', newTornado);
  
  res.status(201).json(newTornado);
});

app.get('/api/stats', (req, res) => {
  const activeTornadoes = tornadoes.filter(t => t.status === 'active');
  const efDistribution = {};
  
  activeTornadoes.forEach(t => {
    efDistribution[t.efScale] = (efDistribution[t.efScale] || 0) + 1;
  });
  
  res.json({
    totalActive: activeTornadoes.length,
    efDistribution,
    lastUpdated: new Date().toISOString()
  });
});

// Socket.IO connection handling
io.on('connection', (socket) => {
  console.log('Client connected:', socket.id);
  
  // Send current tornado data on connection
  socket.emit('initial-data', tornadoes);
  
  socket.on('disconnect', () => {
    console.log('Client disconnected:', socket.id);
  });
  
  socket.on('request-update', () => {
    socket.emit('tornado-update', tornadoes);
  });
});

// Start server
const PORT = process.env.PORT || 3000;
server.listen(PORT, () => {
  console.log(`Lun Tornado Detection System running on port ${PORT}`);
  startSimulation();
});

module.exports = { app, io, server };
