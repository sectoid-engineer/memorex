# System Patterns

## Architecture and Design

This document outlines the system architecture, key technical decisions, design patterns in use, relationships between components, and critical implementation paths.

The application will follow a simple event-driven architecture. The main components are:
- **Main Application Loop:** A standard Win32 message loop to handle system events.
- **System Tray Manager:** A class responsible for creating and managing the system tray icon and its context menu.
- **Hotkey Manager:** A component to register and listen for the global hotkey.
- **Search Window:** A window class that encapsulates the search UI and its logic. This includes the search input field and the results list.
- **Data Store:** A class that loads the YAML file into a data structure (e.g., a vector of structs) and provides an interface for searching.
- **Fuzzy Search Algorithm:** A function or class that implements the fuzzy search logic.
- **Clipboard Manager:** A utility to handle copying text to the clipboard.
