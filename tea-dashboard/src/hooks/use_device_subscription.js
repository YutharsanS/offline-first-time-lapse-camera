import { useState, useEffect } from "react";
import { pubsub } from "../aws/pubsub";

export function useDeviceSubscription() {
  const [devicesInfo, setDevicesInfo] = useState({});

  useEffect(() => {
    const subscription = pubsub.subscribe({ topics: "tea_factory/troughs/+/display" })
      .subscribe({
        next: (message) => {
          const payload = message;
          console.log("Live Update Received:", payload);

          const topic = message.topic || 
                  message[Object.getOwnPropertySymbols(message).find(s => s.description === 'topic')];

          const topicParts = topic?.split('/') || [];
          const compartmentId = payload.compartment_id || topicParts[2];

          if (compartmentId) {
            setDevicesInfo((prev) => ({
              ...prev,
              [compartmentId]: {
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
  }, []);

  return devicesInfo;
}