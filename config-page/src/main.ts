// Import the CSS file so Vite includes it in the bundle
import './style.css';

document.addEventListener('DOMContentLoaded', () => {
    // Type assertions for strict DOM typing
    const saveBtn = document.getElementById('saveBtn') as HTMLButtonElement | null;
    const troughInput = document.getElementById('troughName') as HTMLInputElement | null;
    const statusEl = document.getElementById('statusMessage') as HTMLDivElement | null;
    const displayEl = document.getElementById('currentTroughDisplay') as HTMLDivElement | null;

    // Safety check to ensure elements exist before attaching listeners
    if (!saveBtn || !troughInput || !statusEl) {
        console.error("Initialization failed: Required DOM elements are missing.");
        return;
    }

    async function fetchCurrentConfig() {
        try {
            const response = await fetch('/api/config-get');
            if (response.ok) {
                const currentName = await response.text();
                // update UI
                displayEl!.textContent = currentName || "Not Set";
            } else {
                displayEl!.textContent = "Error fetching data";
            }
        } catch (error) {
            console.error("Failed to fetch current config:", error);
            displayEl!.textContent = "Connection Error";
        }
    }

    // fetch current config
    fetchCurrentConfig();

    saveBtn.addEventListener('click', async () => {
        const troughName = troughInput.value.trim();

        if (!troughName) {
            statusEl.textContent = "Please enter a valid name.";
            statusEl.className = "status error";
            return;
        }

        statusEl.textContent = "Saving...";
        statusEl.className = "status";

        try {
            const response = await fetch('/api/config-push', {
                method: 'POST',
                headers: { 'Content-Type': 'application/x-www-form-urlencoded' },
                body: `trough_name=${encodeURIComponent(troughName)}`
            });

            if (response.ok) {
                const responseText = await response.text();
                if(responseText === troughName){
                    statusEl.textContent = "Configuration saved successfully!";
                    statusEl.className = "status success";

                    // update the display for new value
                    displayEl!.textContent = troughName;
    
                    // clear input after saving
                    troughInput.value = ''; 
                }else{
                    throw new Error(`Invalid trough name "${responseText}" was saved`);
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