import { useEffect, useState } from "react";
import { useLocation, useNavigate, useParams } from "react-router-dom";
import { enableIotDirectAccess } from "../aws/amplify_config";

import { useSingleDeviceSubscription } from "../hooks/use_single_device_subscription";
import StatusBadge from "../components/status_badge";

export default function DevicePage() {
  const location = useLocation();
  const navigate = useNavigate();
  const { id } = useParams();

  const apiGatewayUrl = import.meta.env.VITE_API_GATEWAY_URL;
  const imageS3Url = import.meta.env.VITE_IMAGE_S3_URL;

  const [device, setDevice] = useState(location.state || null);
  const [loading, setLoading] = useState(!location.state);
  const [error, setError] = useState(null);

  const liveData = useSingleDeviceSubscription(device.mqtt_topic);

  useEffect(() => {
    enableIotDirectAccess();
  }, []);

  useEffect(() => {
    if (device) return;

    async function fetchDevice() {
      try {
        const res = await fetch(`${apiGatewayUrl}/${id}`);
        if (!res.ok) throw new Error("Failed to fetch device");

        const data = await res.json();

        setDevice({
          id: data.id,
          company: data.company,
          compartment_id: data.compartment_id,
          confidence: data.confidence ?? "--",
          factory_id: data.factory_id,
          mqtt_topic: data.mqtt_topic,
          status: data.status ?? "unknown",
          temperature: data.temperature ?? "--",
          images: data.latest_image_key
            ? [`${imageS3Url}${item.latest_image_key}`]
            : [],
        });
      } catch (err) {
        setError(err.message);
      } finally {
        setLoading(false);
      }
    }

    fetchDevice();
  }, [device, id, apiGatewayUrl, imageS3Url]);

  if (loading) return <p>Loading...</p>;
  if (error) return <p>{error}</p>;
  if (!device) return <p>No device data</p>;

  return (
    <div className="min-h-screen bg-gray-100 p-6">
      <button
        onClick={() => navigate("/dashboard")}
        className="mb-4 px-4 py-2 bg-gray-200 rounded-lg"
      >
        ← Back
      </button>

      <div className="bg-white rounded-2xl shadow-md p-6 max-w-4xl mx-auto">
        <div className="flex justify-between items-center">
          <h2 className="text-2xl font-semibold">{device.compartment_id}</h2>
          <StatusBadge status={liveData.status ?? device.status ?? "UNDEFINED"} />
        </div>

        <p className="text-gray-500">
          {device.company} — Factory {device.factory_id}
        </p>

        <div className="mt-6 grid grid-cols-2 gap-6">
          <div>
            <p className="text-gray-500">Confidence</p>
            <p className="text-2xl font-bold">
              {liveData.confidence ?? device.confidence ?? "--"}%
            </p>
          </div>

          <div>
            <p className="text-gray-500">Temperature</p>
            <p className="text-2xl font-bold">
              {liveData.temperature ?? device.temperature ?? "--"}°C
            </p>
          </div>
        </div>

        <h3 className="text-xl font-semibold mt-8 mb-4">Latest Image</h3>

        <div className="grid grid-cols-2 md:grid-cols-4 gap-4">
          {device.images?.map((img, index) => (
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
  );
}