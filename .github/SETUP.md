# Setup Instructions

## First Time Setup

1. **Copy the secrets template**:
   ```bash
   cp secrets.h.example secrets.h
   ```

2. **Edit `secrets.h`** and fill in your credentials:
   - WiFi SSID and password
   - Firebase API Key
   - Firebase Database URL

3. **Compile and upload** to your ESP32

## Security Note

⚠️ The `secrets.h` file is in `.gitignore` and will NOT be committed to the repository. This keeps your sensitive credentials safe.

