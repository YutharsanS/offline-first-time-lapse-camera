import { useState } from "react";
import { signUp, confirmSignUp } from "aws-amplify/auth";
import { useNavigate, Link } from "react-router-dom";

export default function Register() {
  const [username, setUsername] = useState("");
  const [name, setName] = useState("");
  const [email, setEmail] = useState("");
  const [password, setPassword] = useState("");

  const [isConfirming, setIsConfirming] = useState(false);
  const [code, setCode] = useState("");

  const navigate = useNavigate();

  const handleRegister = async () => {
    try {
      await signUp({
        username: username,
        email: email,
        password: password,
        options: {
          userAttributes: {
            email,
            name,
          },
        },
      });

      alert("Account created! Check your email for verification.");
      setIsConfirming(true);
    } catch (err) {
      console.error(err);
      alert(err.message || "Registration failed");
    }
  };

  const handleConfirm = async () => {
    try {
      await confirmSignUp({
        username,
        confirmationCode: code,
      });

      alert("Email verified successfully!");
      navigate("/");
    } catch (err) {
      console.error(err);
      alert(err.message || "Verification failed");
    }
  };

  if (isConfirming) {
    return (
      <div style={styles.container}>
        <div style={styles.card}>
          <h2>Verify Email</h2>
          <p>Enter the code sent to {email}</p>

          <input
            style={styles.input}
            placeholder="6-digit code"
            value={code}
            onChange={(e) => setCode(e.target.value)}
          />

          <button style={styles.button} onClick={handleConfirm}>
            Verify
          </button>
        </div>
      </div>
    );
  }

  return (
    <div style={styles.container}>
      <div style={styles.card}>
        <h2>Create an Account</h2>

        <input
          style={styles.input}
          placeholder="Username"
          value={username}
          onChange={(e) => setUsername(e.target.value)}
        />

        <input
          style={styles.input}
          placeholder="Email"
          value={email}
          onChange={(e) => setEmail(e.target.value)}
        />

        <input
          style={styles.input}
          placeholder="Full Name"
          value={name}
          onChange={(e) => setName(e.target.value)}
        />

        <input
          style={styles.input}
          type="password"
          placeholder="Password"
          value={password}
          onChange={(e) => setPassword(e.target.value)}
        />

        <button style={styles.button} onClick={handleRegister}>
          Register
        </button>

        <p style={{ marginTop: 10 }}>
          Already have an account? <Link to="/" style={styles.link}>
            Login
          </Link>
        </p>
      </div>
    </div>
  );
}

const styles = {
  container: {
    display: "flex",
    justifyContent: "center",
    alignItems: "center",
    height: "100vh",
    backgroundColor: "#f5f5f5",
  },
  card: {
    padding: "2rem",
    borderRadius: "8px",
    backgroundColor: "#ffffff",
    boxShadow: "0 4px 6px rgba(0, 0, 0, 0.1)",
    display: "flex",
    flexDirection: "column",
    width: "300px",
  },
  input: {
    marginBottom: "1rem",
    padding: "0.5rem",
    borderRadius: "4px",
    border: "1px solid #ccc",
  },
  button: {
    padding: "0.7rem",
    backgroundColor: "#007bff",
    color: "white",
    border: "none",
    borderRadius: "4px",
    cursor: "pointer",
  },
  link: {
    color: "#4680c6",
    textDecoration: "underline",
    fontWeight: "500",
    cursor: "pointer"
  }
};