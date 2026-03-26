import { useEffect, useState } from "react";
import { useNavigate } from "react-router-dom";

import { Amplify } from 'aws-amplify';
import { PubSub } from '@aws-amplify/pubsub';

// 1. First argument is empty {} because we aren't using standard Cognito config
// 2. Second argument injects your raw IAM keys
Amplify.configure({}, {
  Auth: {
    credentialsProvider: {
      getCredentialsAndIdentityId: async () => {
        return {
          credentials: {
            accessKeyId: import.meta.env.VITE_ACCESS_KEY_ID,
            secretAccessKey: import.meta.env.VITE_ACCESS_KEY_SECRET,
          },
          // Amplify v6 requires this field, but you can pass a dummy string
          identityId: "factory-dashboard-user" 
        };
      },
      clearCredentialsAndIdentityId: () => {} // Required empty function
    }
  }
});

// Your PubSub instance stays exactly the same
const pubsub = new PubSub({
  region: import.meta.env.VITE_REGION,
  endpoint: `wss://${import.meta.env.VITE_DOMAIN_NAME}/mqtt`
});

function StatusBadge({ status }) {
  console.log("STATUS", status);
  const styles = {
    OPTIMAL: "bg-green-100 text-green-700",
    UNDER_WITHERED: "bg-blue-100 text-blue-700",
    FULLY_DRIED: "bg-yellow-100 text-yellow-700",
    OVER_WITHERED: "bg-red-100 text-red-700",
    UNDEFINED: "bg-gray-100 text-gray-500",
  };

  const labels = {
    OPTIMAL: "Optimal",
    UNDER_WITHERED: "Under-withered",
    FULLY_DRIED: "Fully Dried",
    OVER_WITHERED: "Over-withered",
    UNDEFINED: "Undefined",
  };

  return (
    <span className={`px-3 py-1 rounded-full text-sm font-medium ${styles[status]}`}>
      {labels[status]}
    </span>
  );
}

function DeviceCard({ device, liveData, onSelect }) {
  // Use liveData if available, otherwise fallback to initial device data
  const confidence = liveData?.confidence ?? device.confidence;
  const status = liveData?.status ?? device.status;
  const temperature = liveData?.temperature ?? device.temperature;
  
  return (
    <div
      onClick={() => onSelect(device)}
      className="bg-white shadow-md rounded-2xl p-5 cursor-pointer hover:shadow-xl transition"
    >
      <div className="flex justify-between items-center">
        <h2 className="text-lg font-semibold">{device.id}</h2>
        <StatusBadge status={status} />
      </div>

      <p className="text-gray-500 text-sm mt-1">{device.location}</p>

      <div className="mt-4 grid grid-cols-2 gap-4 text-sm">
        <div>
          <p className="text-gray-500">Confidence</p>
          <p className="font-bold text-gray-800">{confidence}</p>
        </div>
        <div>
          <p className="text-gray-500">Temperature</p>
          <p className="font-bold text-gray-800">{temperature} kPa</p>
        </div>
      </div>
    </div>
  );
}

export default function Dashboard() {
  const apiGatewayUrl = import.meta.env.VITE_API_GATEWAY_URL;
  const imageS3Url = import.meta.env.VITE_IMAGE_S3_URL;
  const [devices, setDevices] = useState([]);
  const [selectedDevice, setSelectedDevice] = useState(null);
  const [loading, setLoading] = useState(true);
  const [error, setError] = useState(null);
  const navigate = useNavigate();
  const [devicesInfo, setDevicesInfo] = useState({});

  useEffect(() => {

    async function fetchDevices() {
      if (!apiGatewayUrl) {
        setError("VITE_API_GATEWAY_URL is not set");
        setLoading(false);
        return;
      }

      try {
        const response = await fetch(apiGatewayUrl, {
          method: "GET",
        });

        if (!response.ok) {
          throw new Error("Failed to fetch devices");
        }

        const data = await response.json();

        const formatted = data.map(item => ({
          id: item.compartment_id,
          confidence: item.confidence,
          temperature: 0, // placeholder
          location: "Factory A", // placeholder
          images: item.latest_image_key
            ? [`${imageS3Url}${item.latest_image_key}`]
            : [],
          status: item.status
        }));
        
        setDevices(formatted);

        // pseudo example of MQTT
        // const client = connectToIoT();

        // client.on("message", (msg) => {
        //     setDevices(prev =>
        //     prev.map(d =>
        //         d.id === msg.device_id
        //         ? { ...d, temperature: msg.temperature, confidence: msg.confidence }
        //         : d
        //     )
        //     );
        // });

        // return () => client.disconnect();

      } catch (err) {
        // Normalizing ensures we always have a displayable string
        const errorMessage = err instanceof Error ? err.message : String(err);
        setError(errorMessage);
      } finally {
        setLoading(false);
      }
    }

    fetchDevices();
  }, [apiGatewayUrl]);

  useEffect(() => {
    const subscription = pubsub.subscribe({topics: "tea_factory/troughs/+/display"})
     .subscribe({
      next: (message) => {
        const payload = message;

        // console.log("Live Update Received:", payload);

        if(payload?.compartment_id){
          setDevicesInfo((prev) => ({
            ...prev,
            [payload.compartment_id]: {
              status: payload.status,
              confidence: payload.confidence
            }
          }));
        }
      },
      error: (err) => console.error("MQTT Subscription error:", err),
      complete: () => console.log("Subscription closed"),
     });

     return () => {
      console.log("Unsubscribing from PubSub...");
      subscription.unsubscribe();
     }
  }, []);

  // ------- Add below use effect when all data is required from DynamoDB is present. Aka, replace placeholders with actual data from DynamoDB -------

  // AbortController implementation to prevent memory leaks on unmounted components
  // useEffect(() => {
  //   const controller = new AbortController(); // 1. Create the controller
  //   const signal = controller.signal;

  //   const fetchDevices = async () => {
  //     try {
  //       const response = await fetch(apiGatewayUrl, { signal }); // 2. Pass the signal
  //       const data = await response.json();
  //       setDevices(data);
  //     } catch (err) {
  //       if (err.name === 'AbortError') {
  //         console.log('Fetch aborted'); // Ignore abortion "errors"
  //       } else {
  //         setError(err.message);
  //       }
  //     }
  //   };

  //   fetchDevices();

  //   return () => {
  //     controller.abort(); // 3. Cleanup: Cancel the request on unmount
  //   };
  // }, []);

  if (loading) {
    return (
      <div className="min-h-screen bg-gray-100 p-6">
        <h1 className="text-3xl font-bold mb-6 text-center text-gray-800">
          Tea Withering Monitoring Dashboard
        </h1>
        <p className="text-center">Loading...</p>
      </div>
    );
  }

  if (error) {
    return (
      <div className="min-h-screen bg-gray-100 p-6">
        <h1 className="text-3xl font-bold mb-6">Tea Withering Monitoring Dashboard</h1>
        <p className="text-red-500">Error: {error}</p>
      </div>
    );
  }

  return (
    <div className="min-h-screen bg-gray-100 p-6">
      <h1 className="text-3xl font-bold mb-6 text-center text-orange-800">
        Tea Withering Monitoring Dashboard
      </h1>

      {!selectedDevice ? (
        <div className="grid grid-cols-1 sm:grid-cols-2 lg:grid-cols-3 gap-6">
          {devices.map((device) => (
            <DeviceCard
              key={device.id}
              device={device}
              liveData={devicesInfo[device.id]}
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
                <p className="text-gray-500">Confidence</p>
                <p className="text-2xl font-bold text-gray-800">
                  {selectedDevice.confidence}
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
              Latest Image
            </h3>

            <div className="grid grid-cols-2 md:grid-cols-4 gap-4">
              {selectedDevice.images?.map((img, index) => (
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
