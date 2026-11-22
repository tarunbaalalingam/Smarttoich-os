"""
SmartTouch AI Assistant
Cloud-based AI teaching assistant using OpenAI or Google Gemini API.
"""

import os
import json
from pathlib import Path


class AIAssistant:
    """AI teaching assistant for SmartTouch"""
    
    def __init__(self, config):
        self.config = config
        self.api_key = config.ai_api_key
        self.model = config.ai_model
        self.enabled = config.ai_enabled
        self.conversation_history = []
    
    def ask(self, question, language="en"):
        """Ask the AI assistant a question"""
        if not self.enabled or not self.api_key:
            return "AI Assistant is not configured. Please set your API key in settings."
        
        try:
            # Try OpenAI first
            if "gpt" in self.model:
                return self._ask_openai(question, language)
            elif "gemini" in self.model:
                return self._ask_gemini(question, language)
            else:
                return self._ask_openai(question, language)
        except Exception as e:
            return f"AI error: {str(e)}"
    
    def _ask_openai(self, question, language="en"):
        """Ask OpenAI API"""
        try:
            from openai import OpenAI
            client = OpenAI(api_key=self.api_key)
            
            system_prompt = self._get_system_prompt(language)
            self.conversation_history.append({"role": "user", "content": question})
            
            response = client.chat.completions.create(
                model=self.model,
                messages=[
                    {"role": "system", "content": system_prompt},
                    *self.conversation_history[-10:]  # Last 10 messages
                ],
                max_tokens=500,
                temperature=0.7
            )
            
            answer = response.choices[0].message.content
            self.conversation_history.append({"role": "assistant", "content": answer})
            return answer
        except ImportError:
            return "OpenAI library not installed. Run: pip3 install openai"
        except Exception as e:
            return f"OpenAI error: {str(e)}"
    
    def _ask_gemini(self, question, language="en"):
        """Ask Google Gemini API"""
        try:
            import google.generativeai as genai
            genai.configure(api_key=self.api_key)
            model = genai.GenerativeModel(self.model)
            response = model.generate_content(question)
            return response.text
        except ImportError:
            return "Google Gemini library not installed. Run: pip3 install google-generativeai"
        except Exception as e:
            return f"Gemini error: {str(e)}"
    
    def _get_system_prompt(self, language="en"):
        """Get system prompt based on language"""
        prompts = {
            "en": (
                "You are SmartTouch AI, a helpful teaching assistant for Indian classrooms. "
                "You help teachers with lesson planning, explaining concepts, solving problems, "
                "and creating educational content. Keep answers clear, concise, and appropriate "
                "for school students. Support CBSE and state board curricula."
            ),
            "ta": (
                "நீங்கள் SmartTouch AI, இந்திய வகுப்பறைகளுக்கான உதவியாளர். "
                "ஆசிரியர்களுக்கு பாடத்திட்டம், கருத்து விளக்கம், பிரச்சினை தீர்வு மற்றும் "
                "கல்வி உள்ளடக்கம் உருவாக்க உதவுங்கள்."
            ),
            "hi": (
                "आप SmartTouch AI हैं, भारतीय कक्षाओं के लिए एक सहायक शिक्षण सहायक। "
                "शिक्षकों को पाठ्यक्रम योजना, अवधारणाओं की व्याख्या, समस्याओं को हल करने और "
                "शैक्षिक सामग्री बनाने में मदद करें।"
            )
        }
        return prompts.get(language, prompts["en"])
    
    def solve_math(self, problem, language="en"):
        """Solve a math problem step by step"""
        prompt = f"Solve this math problem step by step, showing all work: {problem}"
        return self.ask(prompt, language)
    
    def explain_concept(self, concept, language="en"):
        """Explain a concept simply"""
        prompt = f"Explain this concept simply for school students: {concept}"
        return self.ask(prompt, language)
    
    def create_quiz(self, topic, num_questions=5, language="en"):
        """Create a quiz on a topic"""
        prompt = (
            f"Create a {num_questions}-question multiple choice quiz on: {topic}\n"
            "Format each question with options A, B, C, D and indicate the correct answer."
        )
        return self.ask(prompt, language)
    
    def clear_history(self):
        """Clear conversation history"""
        self.conversation_history = []

