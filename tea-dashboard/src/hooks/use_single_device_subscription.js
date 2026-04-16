import { useEffect, useState } from "react";
import { pubsub } from "../aws/pubsub";

export function useSingleDeviceSubscription(id) {
  const [liveData, setLiveData] = useState({});

  useEffect(() => {
    if (!id) return;

    const topic = `tea_factory/troughs/${id}/display`;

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
  }, [id]);

  return liveData;
}