import { useState } from "react";

const mockDevices = [
  {
    id: "TROUGH-01",
    location: "Factory A - Line 1",
    moisture: 58,
    temperature: 1.2,
    status: "READY",
    images: Array.from({ length: 12 }, (_, i) => 
      `https://picsum.photos/200?random=${i + 1}`
    ),
  },
  {
    id: "TROUGH-02",
    location: "Factory A - Line 2",
    moisture: 66,
    temperature: 0.9,
    status: "NOT_WITHERED",
    images: Array.from({ length: 12 }, (_, i) => 
      `https://picsum.photos/200?random=${i + 20}`
    ),
  },
  {
    id: "TROUGH-03",
    location: "Factory B - Line 1",
    moisture: 52,
    temperature: 1.8,
    status: "OVER_WITHERED",
    images: Array.from({ length: 12 }, (_, i) => 
      `https://picsum.photos/200?random=${i + 40}`
    ),
  },
];

function StatusBadge({ status }) {
  const styles = {
    READY: "bg-green-100 text-green-700",
    NOT_WITHERED: "bg-blue-100 text-blue-700",
    TURN_OVER: "bg-yellow-100 text-yellow-700",
    OVER_WITHERED: "bg-red-100 text-red-700",
  };

  const labels = {
    READY: "Fully Withered",
    NOT_WITHERED: "Not Withered",
    TURN_OVER: "Ready to Turn Over",
    OVER_WITHERED: "Over Withered ⚠",
  };

  return (
    <span className={`px-3 py-1 rounded-full text-sm font-medium ${styles[status]}`}>
      {labels[status]}
    </span>
  );
}

function DeviceCard({ device, onSelect }) {
  return (
    <div
      onClick={() => onSelect(device)}
      className="bg-white shadow-md rounded-2xl p-5 cursor-pointer hover:shadow-xl transition"
    >
      <div className="flex justify-between items-center">
        <h2 className="text-lg font-semibold">{device.id}</h2>
        <StatusBadge status={device.status} />
      </div>

      <p className="text-gray-500 text-sm mt-1">{device.location}</p>

      <div className="mt-4 grid grid-cols-2 gap-4 text-sm">
        <div>
          <p className="text-gray-500">Moisture</p>
          <p className="font-bold text-gray-800">{device.moisture}%</p>
        </div>
        <div>
          <p className="text-gray-500">Temperature</p>
          <p className="font-bold text-gray-800">{device.temperature} kPa</p>
        </div>
      </div>
    </div>
  );
}

export default function App() {
  const [selectedDevice, setSelectedDevice] = useState(null);

  return (
    <div className="min-h-screen bg-gray-100 p-6">
      <h1 className="text-3xl font-bold mb-6">
        Tea Withering Monitoring Dashboard
      </h1>

      {!selectedDevice ? (
        <div className="grid grid-cols-1 sm:grid-cols-2 lg:grid-cols-3 gap-6">
          {mockDevices.map((device) => (
            <DeviceCard
              key={device.id}
              device={device}
              onSelect={setSelectedDevice}
            />
          ))}
        </div>
      ) : (
        <div>
          <button
            onClick={() => setSelectedDevice(null)}
            className="mb-4 px-4 py-2 bg-gray-200 hover:bg-gray-300 text-gray-700 rounded-lg transition-colors"
          >
            ← Back to Devices
          </button>

          <div className="bg-white shadow-lg rounded-2xl p-6">
            <div className="flex justify-between items-center">
              <h2 className="text-2xl font-semibold">
                {selectedDevice.id}
              </h2>
              <StatusBadge status={selectedDevice.status} />
            </div>

            <p className="text-gray-500 mt-1">
              {selectedDevice.location}
            </p>

            <div className="mt-6 grid grid-cols-2 gap-6">
              <div>
                <p className="text-gray-500">Moisture</p>
                <p className="text-2xl font-bold text-gray-800">
                  {selectedDevice.moisture}%
                </p>
              </div>

              <div>
                <p className="text-gray-500">Temperature</p>
                <p className="text-2xl font-bold text-gray-800">
                  {selectedDevice.temperature} kPa
                </p>
              </div>
            </div>

            <h3 className="text-xl font-semibold mt-8 mb-4">
              Last 12 Images
            </h3>

            <div className="grid grid-cols-2 md:grid-cols-4 gap-4">
              {selectedDevice.images.map((img, index) => (
                <img
                  key={index}
                  src={img}
                  alt="Tea leaf"
                  className="rounded-xl shadow-sm"
                />
              ))}
            </div>
          </div>
        </div>
      )}
    </div>
  );
}


// import { useEffect, useState } from "react";

// function App() {
//   const [devices, setDevices] = useState([]);
//   const [loading, setLoading] = useState(true);
//   const [error, setError] = useState(null);

//   useEffect(() => {
//     async function fetchDevices() {
//       try {
//         const response = await fetch(
//           "https://your-api-gateway-url/devices"
//         );

//         if (!response.ok) {
//           throw new Error("Failed to fetch devices");
//         }

//         const data = await response.json();
//         setDevices(data);
//       } catch (err) {
//         setError(err.message);
//       } finally {
//         setLoading(false);
//       }
//     }

//     fetchDevices();
//   }, []);   // empty array [] means “run only on first render.


//   if (loading) return <p>Loading...</p>;
//   if (error) return <p>Error: {error}</p>;

//   return (
//     <div>
//       {devices.map(device => (
//         <div key={device.id}>
//           {device.id} - {device.status}
//         </div>
//       ))}
//     </div>
//   );
// }

// Put await to load immediately