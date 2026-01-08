@page adr001 Async Web Server
# ADR-001: Async Web Server for JPG Streaming {#adr-001}

* **Status:** Accepted
* **Date:** 2026-01-06
* **Deciders:** Yutharsan S.
* **Consulted:** Gemini

## Context and Problem Statement
Basic pipeline implemented using standard WebServer for Esp32 using Arduino framework and it can't be utlized during `delay()` operation due to blocking calls. Also could not simultaneously capture images and send them.

## Decision Drivers
* Blocking call routines addressed by [Polling Issue](https://yutharsans.github.io/intern-diaries/Daily-Reports/Week-04/30-12-2025#problems) using synchrounous methods
* Maximizing CPU Utilization

## Considered Options
* RTOS
* Async Web Server
* Web Server

## Decision Outcome
Chosen option: **Async Web Server**, because it ensures usablility with very little developement friciton.

### Positive Consequences
* It uses RTOS threads under the hood eliminating [Polling Issue](https://yutharsans.github.io/intern-diaries/Daily-Reports/Week-04/30-12-2025#problems)

### Negative Consequences
* It causes [Issue #2: trigger watchdog timer](https://github.com/YutharsanS/Esp32-time-lapse/issues/2)

## Pros and Cons of the Options

### RTOS

* Good, because industry standard
* Good, because robust low level control
* Bad, because **very high development friction**

### Web Server

* Good, easy to implement
* Bad, because causes [Polling Issue](https://yutharsans.github.io/intern-diaries/Daily-Reports/Week-04/30-12-2025#problems)