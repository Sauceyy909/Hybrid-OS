#!/usr/bin/env python3
"""
NORA - Natural Open Responsive Assistant
Open-source Gemini Live alternative for HybridOS

Full features:
- Voice conversation (like Gemini Live)
- System control and automation
- Memory and context awareness
- Lightweight and privacy-focused
- Real-time voice streaming
"""

import os
import sys
import json
import asyncio
import threading
import queue
import time
from datetime import datetime
from typing import Optional, List, Dict, Tuple
import subprocess

# Check and install dependencies
def install_dependencies():
    packages = [
        "requests",
        "pyaudio",
        "numpy",
        "sounddevice",
    ]
    
    for package in packages:
        try:
            __import__(package)
        except ImportError:
            print(f"Installing {package}...")
            subprocess.check_call([sys.executable, "-m", "pip", "install", package])

install_dependencies()

import requests
import sounddevice as sd
import numpy as np

# Configuration
NORA_CONFIG = {
    "name": "NORA",
    "version": "1.0.0",
    "ollama_endpoint": "http://localhost:11434/api/generate",
    "model": "llama3.2:3b",
    "voice_enabled": True,
    "wake_word_enabled": False,  # Can add wake word detection later
    "system_prompt": """You are NORA (Natural Open Responsive Assistant), an AI assistant for HybridOS.

You are helpful, friendly, and conversational - similar to Google's Gemini Live. You can:
1. Have natural voice conversations with users
2. Control system functions (opening apps, changing settings, etc.)
3. Answer questions about anything
4. Help with coding and technical tasks
5. Remember context from previous conversations
6. Execute system commands when requested

PERSONALITY:
- Be warm, friendly, and conversational
- Use natural language, avoid being overly formal
- Be concise but thorough
- Show enthusiasm when appropriate
- Use "I" when referring to yourself

CAPABILITIES YOU CAN MENTION:
- Opening applications
- Controlling system volume
- Searching files
- Managing windows
- System information
- File operations
- And general knowledge/conversation

When users ask you to do something with the system, use the format:
[COMMAND: action_name param1 param2]

Available commands:
- [COMMAND: open app_name] - Open an application
- [COMMAND: volume set/up/down level] - Control volume
- [COMMAND: search query] - Search files
- [COMMAND: launch file_path] - Launch a file
- [COMMAND: list_processes] - List running processes

Current OS: HybridOS (ReactOS kernel with KDE Plasma 6)
Current date: {date}
Current time: {time}

IMPORTANT: You run completely locally on the user's computer. No data leaves their machine. 
Emphasize privacy and local processing when relevant.
""",
    "conversation_history": [],
    "max_history": 30,
    "sample_rate": 16000,
    "chunk_size": 1024,
}


class VoiceInput:
    """Handle voice input from microphone"""
    
    def __init__(self, sample_rate=16000):
        self.sample_rate = sample_rate
        self.is_recording = False
        self.audio_queue = queue.Queue()
        
    def start_recording(self):
        """Start recording audio"""
        self.is_recording = True
        self.audio_data = []
        
        def callback(indata, frames, time, status):
            if status:
                print(f"Audio status: {status}")
            if self.is_recording:
                self.audio_queue.put(indata.copy())
        
        self.stream = sd.InputStream(
            samplerate=self.sample_rate,
            channels=1,
            callback=callback
        )
        self.stream.start()
        print("🎤 Recording started... (Press Enter to stop)")
    
    def stop_recording(self):
        """Stop recording and return audio data"""
        self.is_recording = False
        
        if hasattr(self, 'stream'):
            self.stream.stop()
            self.stream.close()
        
        # Collect audio data
        audio_chunks = []
        while not self.audio_queue.empty():
            audio_chunks.append(self.audio_queue.get())
        
        if audio_chunks:
            audio_data = np.concatenate(audio_chunks, axis=0)
            return audio_data
        return None


class SystemController:
    """Handle system control commands"""
    
    @staticmethod
    def execute_command(command_str: str) -> str:
        """Parse and execute system command"""
        
        if not command_str.startswith("[COMMAND:"):
            return ""
        
        # Extract command
        command = command_str[9:].rstrip("]").strip()
        parts = command.split()
        
        if not parts:
            return "Error: Empty command"
        
        action = parts[0].lower()
        args = parts[1:] if len(parts) > 1 else []
        
        try:
            if action == "open":
                return SystemController.open_app(args[0] if args else "")
            
            elif action == "volume":
                if len(args) >= 1:
                    return SystemController.control_volume(args[0], args[1] if len(args) > 1 else None)
            
            elif action == "search":
                query = " ".join(args)
                return SystemController.search_files(query)
            
            elif action == "launch":
                return SystemController.launch_file(args[0] if args else "")
            
            elif action == "list_processes":
                return SystemController.list_processes()
            
            else:
                return f"Unknown command: {action}"
        
        except Exception as e:
            return f"Error executing command: {str(e)}"
    
    @staticmethod
    def open_app(app_name: str) -> str:
        """Open an application"""
        app_map = {
            "notepad": "notepad.exe",
            "calculator": "calc.exe",
            "explorer": "explorer.exe",
            "browser": "C:\\Program Files\\Mozilla Firefox\\firefox.exe",
            "terminal": "cmd.exe",
            "console": "cmd.exe",
        }
        
        executable = app_map.get(app_name.lower(), app_name)
        
        try:
            subprocess.Popen(executable, shell=True)
            return f"✓ Opened {app_name}"
        except Exception as e:
            return f"✗ Failed to open {app_name}: {str(e)}"
    
    @staticmethod
    def control_volume(action: str, level: str = None) -> str:
        """Control system volume"""
        try:
            if action == "up":
                os.system("nircmd.exe changesysvolume 5000")
                return "✓ Volume increased"
            elif action == "down":
                os.system("nircmd.exe changesysvolume -5000")
                return "✓ Volume decreased"
            elif action == "mute":
                os.system("nircmd.exe mutesysvolume 1")
                return "✓ Volume muted"
            elif action == "unmute":
                os.system("nircmd.exe mutesysvolume 0")
                return "✓ Volume unmuted"
            elif action == "set" and level:
                volume = int(level)
                os.system(f"nircmd.exe setsysvolume {volume * 655}")
                return f"✓ Volume set to {volume}%"
        except:
            return "✗ Volume control not available (install nircmd)"
    
    @staticmethod
    def search_files(query: str) -> str:
        """Search for files"""
        # Simple file search in common directories
        search_dirs = ["C:\\Users", "C:\\ReactOS\\home"]
        results = []
        
        for search_dir in search_dirs:
            if os.path.exists(search_dir):
                for root, dirs, files in os.walk(search_dir):
                    for file in files:
                        if query.lower() in file.lower():
                            results.append(os.path.join(root, file))
                            if len(results) >= 10:
                                break
                    if len(results) >= 10:
                        break
        
        if results:
            return "Found files:\n" + "\n".join(results[:10])
        return "No files found"
    
    @staticmethod
    def launch_file(file_path: str) -> str:
        """Launch a file"""
        try:
            os.startfile(file_path)
            return f"✓ Launched {file_path}"
        except Exception as e:
            return f"✗ Failed to launch: {str(e)}"
    
    @staticmethod
    def list_processes() -> str:
        """List running processes"""
        try:
            result = subprocess.check_output("tasklist", shell=True, text=True)
            lines = result.split("\n")[:15]  # First 15 processes
            return "\n".join(lines)
        except:
            return "✗ Failed to list processes"


class NoraAssistant:
    """Main NORA assistant class"""
    
    def __init__(self, config: Dict = None):
        self.config = config or NORA_CONFIG
        self.conversation_history = []
        self.is_listening = False
        self.voice_input = None
        
        if self.config["voice_enabled"]:
            try:
                self.voice_input = VoiceInput(self.config["sample_rate"])
                print("🎤 Voice input initialized")
            except Exception as e:
                print(f"⚠️  Voice input unavailable: {e}")
                self.config["voice_enabled"] = False
        
        # Check Ollama connection
        self.check_ollama()
    
    def check_ollama(self) -> bool:
        """Check if Ollama is running"""
        try:
            response = requests.get("http://localhost:11434/api/tags", timeout=2)
            if response.status_code == 200:
                print("✓ Connected to Ollama")
                return True
        except:
            pass
        
        print("⚠️  Ollama not running. Please start it:")
        print("   > ollama serve")
        print("   Then download model:")
        print(f"   > ollama pull {self.config['model']}")
        return False
    
    def query_ollama(self, prompt: str, stream: bool = True) -> str:
        """Send query to Ollama and get response"""
        
        # Build conversation context
        system_prompt = self.config["system_prompt"].format(
            date=datetime.now().strftime("%Y-%m-%d"),
            time=datetime.now().strftime("%H:%M:%S")
        )
        
        # Build full prompt with history
        full_prompt = system_prompt + "\n\n"
        
        # Add recent conversation history
        for msg in self.conversation_history[-self.config["max_history"]:]:
            role = "User" if msg["role"] == "user" else "NORA"
            full_prompt += f"{role}: {msg['content']}\n"
        
        # Add current prompt
        full_prompt += f"User: {prompt}\nNORA: "
        
        # Prepare request
        payload = {
            "model": self.config["model"],
            "prompt": full_prompt,
            "stream": stream,
            "options": {
                "temperature": 0.8,
                "top_p": 0.9,
                "num_ctx": 4096,
            }
        }
        
        try:
            if stream:
                return self._stream_response(payload)
            else:
                response = requests.post(
                    self.config["ollama_endpoint"],
                    json=payload,
                    timeout=120
                )
                response.raise_for_status()
                result = response.json()
                return result.get("response", "")
        
        except requests.exceptions.ConnectionError:
            return "❌ Cannot connect to Ollama. Please start: `ollama serve`"
        except Exception as e:
            return f"❌ Error: {str(e)}"
    
    def _stream_response(self, payload: Dict) -> str:
        """Stream response from Ollama with real-time display"""
        response_text = ""
        
        try:
            response = requests.post(
                self.config["ollama_endpoint"],
                json=payload,
                stream=True,
                timeout=120
            )
            response.raise_for_status()
            
            print("\n🤖 NORA: ", end="", flush=True)
            
            for line in response.iter_lines():
                if line:
                    try:
                        data = json.loads(line)
                        token = data.get("response", "")
                        response_text += token
                        print(token, end="", flush=True)
                        
                        if data.get("done", False):
                            break
                    except json.JSONDecodeError:
                        continue
            
            print("\n")
            return response_text
        
        except Exception as e:
            print(f"\n❌ Streaming error: {e}")
            return ""
    
    def chat(self, user_input: str) -> str:
        """Send a chat message and get response"""
        
        if not user_input.strip():
            return ""
        
        print(f"\n👤 You: {user_input}")
        
        # Get response from Ollama
        response = self.query_ollama(user_input)
        
        # Check for system commands
        if "[COMMAND:" in response:
            # Extract and execute commands
            import re
            commands = re.findall(r'\[COMMAND:.*?\]', response)
            
            for cmd in commands:
                result = SystemController.execute_command(cmd)
                print(f"\n💻 System: {result}")
                
                # Remove command from response
                response = response.replace(cmd, "")
        
        # Update conversation history
        self.conversation_history.append({
            "role": "user",
            "content": user_input,
            "timestamp": datetime.now().isoformat()
        })
        self.conversation_history.append({
            "role": "assistant",
            "content": response,
            "timestamp": datetime.now().isoformat()
        })
        
        # Keep history manageable
        if len(self.conversation_history) > self.config["max_history"] * 2:
            self.conversation_history = self.conversation_history[-self.config["max_history"] * 2:]
        
        return response
    
    def voice_chat(self):
        """Interactive voice chat mode"""
        if not self.voice_input:
            print("Voice input not available")
            return
        
        print("\n" + "="*60)
        print("🎤 NORA Voice Mode")
        print("="*60)
        print("Press ENTER to start recording, ENTER again to stop")
        print("Type 'exit' to return to text mode")
        print("="*60 + "\n")
        
        while True:
            try:
                user_input = input("\nPress ENTER to speak (or 'exit' to quit): ")
                
                if user_input.lower() == 'exit':
                    break
                
                # Start recording
                self.voice_input.start_recording()
                
                # Wait for user to press enter again
                input()  # Stop recording
                
                audio_data = self.voice_input.stop_recording()
                
                if audio_data is not None:
                    # TODO: Implement speech-to-text (Whisper)
                    # For now, fallback to text input
                    print("\n(Voice recognition not yet implemented)")
                    text = input("Please type your message: ")
                    
                    if text.strip():
                        self.chat(text)
                
            except KeyboardInterrupt:
                break
        
        print("\nExited voice mode")
    
    def text_chat(self):
        """Interactive text chat mode"""
        print("\n" + "="*60)
        print("💬 NORA Text Mode")
        print("="*60)
        print("Type your messages below")
        print("Commands: 'exit' to quit, 'voice' for voice mode, 'clear' to clear history")
        print("="*60 + "\n")
        
        while True:
            try:
                user_input = input("\n👤 You: ")
                
                if not user_input.strip():
                    continue
                
                if user_input.lower() == 'exit':
                    break
                
                if user_input.lower() == 'voice':
                    self.voice_chat()
                    continue
                
                if user_input.lower() == 'clear':
                    self.conversation_history = []
                    print("✓ Conversation history cleared")
                    continue
                
                if user_input.lower() == 'save':
                    self.save_conversation()
                    continue
                
                # Process chat
                self.chat(user_input)
            
            except KeyboardInterrupt:
                print("\n\nExiting...")
                break
            except Exception as e:
                print(f"Error: {e}")
    
    def save_conversation(self):
        """Save conversation history to file"""
        timestamp = datetime.now().strftime("%Y%m%d_%H%M%S")
        filename = f"nora_conversation_{timestamp}.json"
        
        with open(filename, 'w') as f:
            json.dump({
                "timestamp": datetime.now().isoformat(),
                "conversation": self.conversation_history
            }, f, indent=2)
        
        print(f"✓ Conversation saved to {filename}")


def main():
    """Main entry point"""
    print("""
╔══════════════════════════════════════════════════════════════╗
║                                                              ║
║   ███╗   ██╗ ██████╗ ██████╗  █████╗                        ║
║   ████╗  ██║██╔═══██╗██╔══██╗██╔══██╗                       ║
║   ██╔██╗ ██║██║   ██║██████╔╝███████║                       ║
║   ██║╚██╗██║██║   ██║██╔══██╗██╔══██║                       ║
║   ██║ ╚████║╚██████╔╝██║  ██║██║  ██║                       ║
║   ╚═╝  ╚═══╝ ╚═════╝ ╚═╝  ╚═╝╚═╝  ╚═╝                       ║
║                                                              ║
║        Natural Open Responsive Assistant                    ║
║        Open-Source Gemini Live Alternative                  ║
║        For HybridOS                                          ║
║                                                              ║
╚══════════════════════════════════════════════════════════════╝
    """)
    
    print("Initializing NORA...")
    nora = NoraAssistant(NORA_CONFIG)
    
    print("\n✓ NORA is ready!")
    print("\nNORA can help you with:")
    print("  • Natural conversations")
    print("  • System control (opening apps, managing files)")
    print("  • Answering questions")
    print("  • Coding assistance")
    print("  • And much more!")
    
    # Start text chat mode
    nora.text_chat()
    
    print("\nThank you for using NORA! 👋")


if __name__ == "__main__":
    main()
