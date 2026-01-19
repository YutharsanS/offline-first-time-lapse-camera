import { useTimelapse } from "./hooks/useTimelapse" 

const App = () => {
  const {
    status, progress, details, videoUrl, error, generateTimelapse, reset, cleanUpStaging, cleanupStatus
  } = useTimelapse();

  const isProcessing = ['downloading', 'extracting', 'encoding'].includes(status);

  return (
    <div style={{ maxWidth: '600px', margin: '2rem auto', fontFamily: 'sans-serif' }}>
      <h1>Timelapse Generator</h1>

      {/* ERROR DISPLAY */}
      {status === 'error' && (
        <div style={{ color: 'red', marginBottom: '1rem', padding: '10px', border: '1px solid red' }}>
          <strong>Error:</strong> {error}
          <button onClick={reset} style={{ marginLeft: '10px' }}>Retry</button>
        </div>
      )}

      {/* CONTROLS */}
      {status === 'idle' && (
        <button
          onClick={generateTimelapse}
          style={{ padding: '10px 20px', fontSize: '1.1rem', cursor: 'pointer' }}
        >
          Start Processing
        </button>
      )}

      {/* PROGRESS BAR */}
      {isProcessing && (
        <div style={{ marginTop: '20px' }}>
          <div style={{ marginBottom: '5px', fontWeight: 'bold' }}>
            {status.toUpperCase()}... <span style={{ fontWeight: 'normal' }}>{details}</span>
          </div>

          <div style={{ width: '100%', height: '20px', background: '#eee', borderRadius: '4px' }}>
            <div style={{
              width: `${progress}%`,
              height: '100%',
              background: '#4CAF50',
              borderRadius: '4px',
              transition: 'width 0.2s'
            }} />
          </div>
          <div style={{ textAlign: 'right', fontSize: '0.8rem' }}>{progress}%</div>
        </div>
      )}

      {/* VIDEO PLAYER */}
      {status === 'done' && videoUrl && (
        <div style={{ marginTop: '20px' }}>
          <video
            controls
            src={videoUrl}
            style={{ width: '100%', borderRadius: '8px' }}
          />

          <div style={{ marginTop: '1rem', display: 'flex', gap: '10px' }}>
            <a
              href={videoUrl}
              download={`timelapse-${Date.now()}.mp4`}
              style={{ textDecoration: 'none' }}
            >
              <button style={{ padding: '8px 16px' }}>Download Video</button>
            </a>

            <button onClick={reset} style={{ padding: '8px 16px' }}>
              Create Another
            </button>

            {/* Cleanup Button */}
                <button 
                  onClick={cleanUpStaging}
                  disabled={cleanupStatus === 'cleaning' || cleanupStatus === 'cleaned'}
                  style={{ 
                    padding: '10px 20px',
                    marginLeft: 'auto', 
                    background: cleanupStatus === 'error' ? '#ffcdd2' : '#f5f5f5',
                    color: cleanupStatus === 'error' ? '#c62828' : '#333',
                    border: '1px solid #ccc',
                    cursor: cleanupStatus === 'cleaning' ? 'wait' : 'pointer'
                  }}
                >
                  {cleanupStatus === 'idle' && 'Clean Up Staging'}
                  {cleanupStatus === 'cleaning' && 'Cleaning...'}
                  {cleanupStatus === 'cleaned' && '✨ Cleaned!'}
                  {cleanupStatus === 'error' && 'Failed (Retry)'}
                </button>
          </div>
        </div>
      )}
    </div>
  );
};

export default App
