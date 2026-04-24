import { useEffect, useState } from "react";
import { useNavigate } from "react-router-dom";
import { handleSignOut, enableIotDirectAccess } from "../aws/amplify_config";
import { useDeviceSubscription } from "../hooks/use_device_subscription";
import DeviceCard from "../components/device_card";

export default function Dashboard() {
  const apiGatewayUrl = import.meta.env.VITE_API_GATEWAY_URL;
  const imageS3Url = import.meta.env.VITE_IMAGE_S3_URL;

  const [devices, setDevices] = useState([]);
  const [loading, setLoading] = useState(true);
  const [error, setError] = useState(null);

  const navigate = useNavigate();
  const devicesInfo = useDeviceSubscription(devices || []);

  useEffect(() => {
    enableIotDirectAccess();
  }, []);

  useEffect(() => {
    async function fetchDevices() {
      try {
        const response = await fetch(apiGatewayUrl);
        if (!response.ok) throw new Error("Failed to fetch devices");

        const data = await response.json();

        const formatted = data.map((item) => ({
          id: item.id,
          company: item.company,
          compartment_id: item.compartment_id,
          confidence: item.confidence ?? "--",
          factory_id: item.factory_id,
          mqtt_topic: item.mqtt_topic,
          status: item.status ?? "unknown",
          temperature: item.temperature ?? "--",
          images: item.latest_image_key
            ? [`${imageS3Url}${item.latest_image_key}`]
            : [],
        }));

        setDevices(formatted);
      } catch (err) {
        setError(err.message);
      } finally {
        setLoading(false);
      }
    }

    fetchDevices();
  }, [apiGatewayUrl, imageS3Url]);

  const onLogoutClick = async () => {
    handleSignOut();
    navigate("/");
  };

  if (loading) return <p>Loading factory data...</p>;
  if (error) return <p>Error: {error}</p>;

  return (
    <div className="min-h-screen bg-gray-100 p-6">
      <div className="flex justify-between items-center mb-6 max-w-6xl mx-auto">
        <h1 className="text-3xl font-bold text-orange-800">
          Tea Withering Monitoring Dashboard
        </h1>

        <button
          onClick={onLogoutClick}
          className="bg-red-500 hover:bg-red-600 text-white px-4 py-2 rounded-lg"
        >
          Log Out
        </button>
      </div>

      <div className="grid grid-cols-1 sm:grid-cols-2 lg:grid-cols-3 gap-6 max-w-6xl mx-auto">
        {devices.map((device) => (
          <DeviceCard
            key={device.compartment_id}
            device={device}
            liveData={devicesInfo[device.id]}
            onSelect={(selected) =>
              navigate(`/device/${selected.id}`, { state: selected })
            }
          />
        ))}
      </div>
    </div>
  );
}