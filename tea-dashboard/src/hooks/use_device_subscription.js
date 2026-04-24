import { useState, useEffect } from "react";
import { pubsub } from "../aws/pubsub";

export function useDeviceSubscription(devices) {
  const [devicesInfo, setDevicesInfo] = useState({});

  useEffect(() => {
    if (!devices || !Array.isArray(devices) || devices.length === 0) {
      return;
    }
    const topics = devices.map(d => d.mqtt_topic).filter(Boolean);
      
    if (topics.length === 0) return;

    const subscription = pubsub.subscribe({ topics })
      .subscribe({
        next: (message) => {
          const payload = message;
          console.log("Live Update Received:", payload);

          const topicSymbol = Object.getOwnPropertySymbols(payload)
            .find(sym => sym.toString().includes("topic"));

          const topic = topicSymbol ? payload[topicSymbol] : null;

          const deviceId = devices.find(
            (d) => d.mqtt_topic === topic
          )?.id;

          if (deviceId) {
            setDevicesInfo((prev) => ({
              ...prev,
              [deviceId]: {
                status: payload.status,
                confidence: payload.confidence,
                temperature: payload.temperature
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
    };
  }, [devices]);

  return devicesInfo;
}