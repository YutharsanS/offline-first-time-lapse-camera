export default function StatusBadge({ status }) {
  const styles = {
    OPTIMAL: "bg-green-100 text-green-700",
    UNDER_WITHERED: "bg-blue-100 text-blue-700",
    FULLY_DRIED: "bg-yellow-100 text-yellow-700",
    OVER_WITHERED: "bg-red-100 text-red-700",
    UNDEFINED: "bg-gray-100 text-gray-500",
  };

  const labels = {
    OPTIMAL: "OPTIMAL",
    UNDER_WITHERED: "UNDER-WITHERED",
    FULLY_DRIED: "FULLY-DRIED",
    OVER_WITHERED: "OVER-WITHERED",
    UNDEFINED: "UNDEFINED",
  };

  const normalized = status
    ?.toUpperCase()
    .replace(/[\s-]+/g, "_");

  return (
    <span
      className={`px-3 py-1 rounded-full text-sm font-medium ${
        styles[normalized] || styles.UNDEFINED
      }`}
    >
      {labels[normalized] || labels.UNDEFINED}
    </span>
  );
}