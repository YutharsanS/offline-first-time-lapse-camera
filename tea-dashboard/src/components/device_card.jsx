import StatusBadge from "./status_badge";

export default function DeviceCard({ device, liveData, onSelect }) {
  const confidence = liveData?.confidence ?? device.confidence;
  const status = liveData?.status ?? device.status;
  const temperature = liveData?.temperature ?? device.temperature;

  return (
    <div
      onClick={() => onSelect(device)}
      className="bg-white rounded-2xl shadow-md p-6 cursor-pointer hover:shadow-lg transition"
    >
      <div className="flex justify-between items-center">
        <h2 className="text-lg font-semibold">{device.compartment_id}</h2>
        <StatusBadge status={status} />
      </div>

      <p className="text-gray-500 text-sm mt-1">{device.company}</p>

      <div className="mt-4 grid grid-cols-2 gap-4 text-sm text-left">
        <div>
          <p className="text-gray-500">Confidence</p>
          <p className="font-bold text-gray-800">{confidence}%</p>
        </div>

        <div>
          <p className="text-gray-500">Temperature</p>
          <p className="font-bold text-gray-800">{temperature}°C</p>
        </div>
      </div>
    </div>
  );
}