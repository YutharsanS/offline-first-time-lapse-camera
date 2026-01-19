import logger from "./logger";

const BASE_URL = '/api';

const cleanup = async () => {
    logger.debug("Service: sending POST to /api/cleanup");

    const response = await fetch(`${BASE_URL}/cleanup`, {
        method: 'POST',
    })

    if (!response.ok) {
        throw new Error(`Cleanup failed: ${response.status}`)
    }

}

export default { cleanup }