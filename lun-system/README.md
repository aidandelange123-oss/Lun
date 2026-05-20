# 🌪️ Lun - Advanced Tornado Detection System

Lun is a powerful real-time tornado detection and tracking system built for storm chasers. It provides live monitoring, EF scale ratings, escape routes, and dissipation timing.

## Features

- **Real-time Detection**: Monitors tornado activity globally with instant updates
- **EF Scale Classification**: Tracks tornado intensity from EF0 to EF5
- **Live Tracking**: Shows direction, speed, width, and coordinates
- **Escape Routes**: Provides safe evacuation paths based on tornado movement
- **Dissipation Timer**: Estimates time until tornado dissipates
- **WebSocket Updates**: Real-time data streaming to all connected clients
- **Responsive UI**: Modern dashboard that works on desktop and mobile
- **Browser Notifications**: Alerts for new tornado detections

## Tech Stack

- **Backend**: Node.js, Express, Socket.IO
- **Frontend**: HTML5, CSS3, Vanilla JavaScript
- **Real-time**: WebSocket (Socket.IO)

## Installation

```bash
cd lun-system
npm install
```

## Usage

### Start the Server

```bash
npm start
```

The server will start on `http://localhost:3000`

### Access the Dashboard

Open your browser and navigate to:
```
http://localhost:3000
```

## API Endpoints

### GET `/api/tornadoes`
Retrieve all active tornadoes

### GET `/api/tornadoes/:id`
Get details of a specific tornado

### POST `/api/tornadoes/report`
Report a new tornado
```json
{
  "location": "Oklahoma City, OK",
  "coordinates": { "lat": 35.4676, "lon": -97.5164 },
  "efScale": "EF3",
  "speed": 45,
  "direction": 180,
  "width": 500
}
```

### GET `/api/stats`
Get current statistics

## WebSocket Events

### Client Receives:
- `initial-data`: Initial tornado data on connection
- `tornado-detected`: New tornado detected
- `tornado-update`: Regular updates to existing tornadoes
- `tornado-dissipated`: Tornado has dissipated

### Client Sends:
- `request-update`: Request latest data

## Data Structure

### Tornado Object
```javascript
{
  id: "tornado-1234567890-abc123",
  location: "Oklahoma City, OK",
  coordinates: { lat: 35.4676, lon: -97.5164 },
  efScale: "EF3",
  speed: 45,              // mph
  direction: 180,         // degrees
  width: 500,            // yards
  dissipationTime: 30,   // minutes
  detectedAt: "2024-01-15T10:30:00.000Z",
  escapeRoutes: [
    {
      route: "Head N for 5 miles",
      distance: "5 miles",
      safety: "High"
    }
  ],
  status: "active"
}
```

## Simulation Mode

The system includes a simulation mode that generates mock tornado data for demonstration purposes. In production, this would be replaced with real data from weather APIs like:
- NOAA Storm Prediction Center
- National Weather Service
- Weather Underground API

## Customization

### Add Real Weather Data
Replace the `generateMockTornado()` function in `server.js` with actual API calls to weather services.

### Configure Port
Set the `PORT` environment variable:
```bash
PORT=8080 npm start
```

## Safety Disclaimer

⚠️ **IMPORTANT**: This system is for demonstration purposes. Always follow official weather service warnings and emergency procedures. Never rely solely on this system for life-saving decisions.

## License

ISC

## Contributing

Contributions welcome! Please feel free to submit issues and pull requests.

---

Built for storm chasers worldwide 🌪️
