@page adr002 Frontend React Migration
# ADR-002: Migration to React for Frontend Architecture

* **Status:** [ Proposed ]
* **Date:** [2026-01-12]
* **Deciders:** [Yutharsan S.]
* **Consulted:** [Jusail M.]

## Context and Problem Statement
Current frontend is built using Vanilla JavaScript. As the application grows, this will result in code where buiness logic and UI rendering are tightly coupled. This makes the application state difficult to predict and maintain modularity in the code base.

## Decision Drivers
* Project's need for a full fleged interactive web application in the future
* Requirenment for modular codebase
* Complex State Management

## Considered Options
* React (Component-based library)
* Vanilla Java Script (Current implementation)

## Decision Outcome
Chosen option: **React**

React enforces a component based architecture which naturally leads to modularity. Its eco system offers dedicated state management approaches.

### Positive Consequences
* Improved Modularity
* Collaboration 

### Negative Consequences
* Setup Complexity
* Bundle Size 

## Pros and Cons of the Options

### Vanilla JS

* Good, because it's light weight and fast for initial load.
* Bad, because it's hard to maintain
* Bad, it has no built in state management
