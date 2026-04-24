import './style.css';

document.addEventListener('DOMContentLoaded', () => {
    // 1. Type assertions for all required DOM elements
    const saveBtn = document.getElementById('saveBtn') as HTMLButtonElement | null;
    const statusEl = document.getElementById('statusMessage') as HTMLDivElement | null;
    const displayEl = document.getElementById('currentTroughDisplay') as HTMLDivElement | null;

    // Input elements
    const troughIdInput = document.getElementById('troughId') as HTMLInputElement | null;
    const troughRegionInput = document.getElementById('troughRegion') as HTMLInputElement | null;
    const troughFactoryIdInput = document.getElementById('troughFactoryId') as HTMLInputElement | null;

    // 2. Comprehensive safety check
    if (!saveBtn || !troughIdInput || !troughRegionInput || !troughFactoryIdInput || !statusEl || !displayEl) {
        console.error("Initialization failed: Required DOM elements are missing.");
        return;
    }

    async function fetchCurrentConfig() {
        try {
            const response = await fetch('/api/config-get');
            if (response.ok) {
                // Assuming your API returns JSON when dealing with multiple fields
                // e.g., { id: "T-01", region: "North", factoryId: "F-99" }
                const config = await response.json(); 
                
                if (config && config.id) {
                    displayEl!.textContent = `ID: ${config.id} | Region: ${config.region}`;
                } else {
                    displayEl!.textContent = "Not Set";
                }
            } else {
                displayEl!.textContent = "Error fetching data";
            }
        } catch (error) {
            console.error("Failed to fetch current config:", error);
            displayEl!.textContent = "Connection Error";
        }
    }

    // Fetch config on load
    fetchCurrentConfig();

    saveBtn.addEventListener('click', async () => {
        // 3. Extract and trim values from the new inputs
        const troughID = troughIdInput.value.trim();
        const troughRegion = troughRegionInput.value.trim();
        const troughFactoryID = troughFactoryIdInput.value.trim();

        // Validate that all fields are filled
        if (!troughID || !troughRegion || !troughFactoryID) {
            statusEl.textContent = "Please fill out all fields.";
            statusEl.className = "status error";
            return;
        }

        statusEl.textContent = "Saving...";
        statusEl.className = "status";

        // 4. Build the payload
        const frameData = new URLSearchParams();
        frameData.append("trough_id", troughID);
        frameData.append("trough_region", troughRegion);
        frameData.append("trough_factory_id", troughFactoryID);

        try {
            const response = await fetch('/api/config-push', {
                method: 'POST',
                headers: { 'Content-Type': 'application/x-www-form-urlencoded' },
                body: frameData
            });

            if (response.ok) {
                const responseText = await response.text();
                
                // Note: You might want to update your backend to return JSON or a simple "OK" 
                // instead of echoing just the ID, since you are saving multiple things now.
                if (responseText === troughID || responseText === "OK") {
                    statusEl.textContent = "Configuration saved successfully!";
                    statusEl.className = "status success";

                    // Update display
                    displayEl!.textContent = `ID: ${troughID} | Region: ${troughRegion}`;
    
                    // Clear inputs after saving
                    troughIdInput.value = ''; 
                    troughRegionInput.value = '';
                    troughFactoryIdInput.value = '';
                } else {
                    throw new Error(`Unexpected server response: ${responseText}`);
                }
            } else {
                throw new Error(`Server returned ${response.status}`);
            }
        } catch (error) {
            console.error("Camera trap setup error:", error);
            statusEl.textContent = "Failed to save configuration.";
            statusEl.className = "status error";
        }
    });
});