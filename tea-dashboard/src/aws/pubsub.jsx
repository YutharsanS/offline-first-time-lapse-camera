// import { Amplify} from 'aws-amplify';
import { PubSub } from '@aws-amplify/pubsub';

const pubsub = new PubSub({
  region: import.meta.env.VITE_COGNITO_REGION,
  endpoint:
    `wss://${import.meta.env.VITE_COGNITO_IOT_ENDPOINT}/mqtt`
});

export { pubsub };