import { useEffect, useState } from "react";
import { pubsub } from "../aws/pubsub";

export function useSingleDeviceSubscription(topic) {
  const [liveData, setLiveData] = useState({});

  useEffect(() => {
    if (!topic) return;

    console.log("Subscribing to:", topic);

    const subscription = pubsub
      .subscribe({ topics: [topic] })
      .subscribe({
        next: (message) => {
          const payload = message.value || message;

          console.log("Single Device Live Update:", payload);

          setLiveData({
            status: payload?.status,
            confidence: payload?.confidence,
            temperature: payload?.temperature,
          });
        },
        error: (err) =>
          console.error("Single device MQTT error:", err),
        complete: () =>
          console.log("Single device subscription completed"),
      });

    return () => {
      console.log("Unsubscribing from:", topic);
      subscription.unsubscribe();
    };
  }, [topic]);

  return liveData;
}