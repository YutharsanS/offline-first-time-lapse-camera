import { Amplify } from "aws-amplify";
import {signOut} from "aws-amplify/auth";

let isConfigured = false;
let iotEnabled = false;

export function configureAmplify() {
  if (!isConfigured) {
    Amplify.configure(
      {
        Auth: {
          Cognito: {
            userPoolId: import.meta.env.VITE_COGNITO_USER_POOL_ID,
            userPoolClientId: import.meta.env.VITE_COGNITO_APP_CLIENT_ID,
            identityPoolId: import.meta.env.VITE_COGNITO_IDENTITY_POOL_ID,
            loginWith: {
              email: true,
            },
          },
        },
      }
    );
  }
  isConfigured = true;
}

export function enableIotDirectAccess() {
  if (!iotEnabled) {
    Amplify.configure({}, {
      Auth: {
        credentialsProvider: {
          getCredentialsAndIdentityId: async () => {
            return {
              credentials: {
                accessKeyId: import.meta.env.VITE_IOT_ACCESS_KEY,
                secretAccessKey: import.meta.env.VITE_IOT_SECRET_KEY,
              },
              // Amplify v6 requires this field, but you can pass a dummy string
              identityId: "factory-dashboard-user" 
            };
          },
          clearCredentialsAndIdentityId: () => {} // Required empty function
        }
      }
    });
  }
  iotEnabled = true;
}

export async function handleSignOut() {
  await signOut();
}