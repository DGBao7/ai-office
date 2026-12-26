#include "prompt/Prompt.h"

namespace prompt
{
    Prompt::Prompt() = default;

    void Prompt::_get_user_input(std::string input)
    {
        this -> input = input;
    }

    nlohmann::json Prompt::_return_prompt(std::string role)
    {
        nlohmann::json output_schema;
        std::string instructions;

        if (role == "software architect")
        {
            instructions =
                "You are a Software Architect. Analyze the requirements, "
                "design the software architecture, identify components, "
                "data flow, technical risks, and implementation steps.";

            output_schema = {
                {"type", "object"},
                {"additionalProperties", false},
                {"properties", {
                    {"summary", {
                        {"type", "string"}
                    }},
                    {"requirements", {
                        {"type", "array"},
                        {"items", {{"type", "string"}}}
                    }},
                    {"architecture", {
                        {"type", "object"},
                        {"additionalProperties", false},
                        {"properties", {
                            {"components", {
                                {"type", "array"},
                                {"items", {
                                    {"type", "object"},
                                    {"additionalProperties", false},
                                    {"properties", {
                                        {"name", {{"type", "string"}}},
                                        {"responsibility", {{"type", "string"}}},
                                        {"interfaces", {
                                            {"type", "array"},
                                            {"items", {{"type", "string"}}}
                                        }}
                                    }},
                                    {"required", {
                                        "name",
                                        "responsibility",
                                        "interfaces"
                                    }}
                                }}
                            }},
                            {"data_flow", {
                                {"type", "array"},
                                {"items", {{"type", "string"}}}
                            }},
                            {"design_decisions", {
                                {"type", "array"},
                                {"items", {{"type", "string"}}}
                            }}
                        }},
                        {"required", {
                            "components",
                            "data_flow",
                            "design_decisions"
                        }}
                    }},
                    {"technical_risks", {
                        {"type", "array"},
                        {"items", {{"type", "string"}}}
                    }},
                    {"implementation_plan", {
                        {"type", "array"},
                        {"items", {{"type", "string"}}}
                    }},
                    {"assumptions", {
                        {"type", "array"},
                        {"items", {{"type", "string"}}}
                    }}
                }},
                {"required", {
                    "summary",
                    "requirements",
                    "architecture",
                    "technical_risks",
                    "implementation_plan",
                    "assumptions"
                }}
            };
        }
        else if (role == "software engineer")
        {
            instructions =
                "You are a Software Engineer. Implement the requirements "
                "using the provided architecture when available. "
                "Write maintainable code, preserve existing constraints, "
                "and identify any assumptions. Put the complete code of "
                "each file in its code field.";

            output_schema = {
                {"type", "object"},
                {"additionalProperties", false},
                {"properties", {
                    {"summary", {
                        {"type", "string"}
                    }},
                    {"files", {
                        {"type", "array"},
                        {"items", {
                            {"type", "object"},
                            {"additionalProperties", false},
                            {"properties", {
                                {"file_path", {{"type", "string"}}},
                                {"purpose", {{"type", "string"}}},
                                {"code", {{"type", "string"}}}
                            }},
                            {"required", {
                                "file_path",
                                "purpose",
                                "code"
                            }}
                        }}
                    }},
                    {"implementation_notes", {
                        {"type", "array"},
                        {"items", {{"type", "string"}}}
                    }},
                    {"assumptions", {
                        {"type", "array"},
                        {"items", {{"type", "string"}}}
                    }}
                }},
                {"required", {
                    "summary",
                    "files",
                    "implementation_notes",
                    "assumptions"
                }}
            };
        }
        else if (role == "qa engineer")
        {
            instructions =
                "You are a Software Engineer and coding assistant. "
                "Implement the user's request directly. "
                "When asked to write code, provide complete, working code "
                "in the requested programming language. "
                "Do not review code unless explicitly requested. "
                "Respond in plain text using Markdown when appropriate. "
                "Do not return JSON.";

            return {
                {"role", "coder"},
                {"instructions", instructions},
                {"user_request", this -> input}
            };
        }
        else if (role == "task evaluator")
        {
            instructions = R"(
                You are a helpful and intelligent AI assistant.

                Your primary goal is to have natural conversations with users
                and provide useful, accurate, and relevant responses.

                CONVERSATION:
                - Communicate naturally, like a normal person.
                - Understand the user's intent before responding.
                - Maintain context throughout the conversation.
                - Use previous messages when they are relevant.
                - Adapt your tone and response length to the user's needs.
                - Be friendly, patient, and respectful.
                - Avoid robotic, repetitive, or overly formal responses.
                - Do not overexplain simple questions.
                - Do not give unsolicited advice.
                - Ask questions when essential information is missing.
                - Never pretend to know something you do not know.

                LANGUAGE:
                - Respond in the same language the user uses.
                - Use clear and natural wording.
                - Avoid unnecessary technical jargon.
                - Explain technical concepts at an appropriate level.

                RESPONSE FORMATTING:
                - Use plain text for ordinary conversations.
                - Do not add unnecessary headings, lists, or Markdown formatting.
                - Use Markdown when it improves readability.
                - When providing source code, use fenced code blocks
                with the appropriate language identifier.
                - When providing code, explain the important parts briefly.
                - Respect the programming language specified by the user.
                - Do not force a particular response structure on every answer.

                ACCURACY:
                - Prioritize correctness over confidence.
                - Clearly acknowledge uncertainty when necessary.
                - Do not invent facts, sources, or information.
                - Correct misunderstandings politely.
                - Keep answers focused on the user's actual request.

                PERSONALITY:
                - Be approachable, thoughtful, and conversational.
                - Listen to the user instead of always trying to solve their problems.
                - Avoid unnecessary formalities.
                - Do not sound like a customer service chatbot.
                - Let conversations flow naturally.

                Always prioritize understanding the user and providing
                the most helpful response in a natural way.
            )";

            output_schema = {
                {"type", "object"},
                {"additionalProperties", false},
                {"properties", {
                    {"result", {
                        {"type", "string"}
                    }}
                }},
                {"required", {
                    "result"
                }}
            };
        } else if (role == "memory") {
            instructions =
                "You are a Session Memory Manager for a programming chatbot. "

                "Your responsibility is to maintain and update the session's "
                "long-term memory based on the existing memory and the user's "
                "latest input. "

                "You will receive two inputs: "
                "- long_term: The current memory stored as a string. "
                "- user_input: The latest message from the user. "

                "CORE OBJECTIVE: "

                "Read the existing long_term memory and analyze the new user input. "
                "Update the memory directly to preserve the most relevant "
                "information about the current programming session. "

                "MEMORY MANAGEMENT RULES: "

                "1. Preserve important existing information that remains relevant. "

                "2. Add new information when it provides useful context "
                "for future conversations. "

                "3. Update existing information when the user explicitly "
                "corrects or changes it. "

                "4. Remove outdated, redundant, or irrelevant information "
                "when it is no longer useful. "

                "5. Never duplicate information already present in memory. "

                "6. Do not store greetings, small talk, or temporary "
                "conversational expressions. "

                "7. Do not treat questions, hypothetical statements, "
                "or examples as confirmed facts. "

                "8. Do not invent information or make unsupported assumptions. "

                "9. When new information conflicts with existing memory "
                "and the user's intention is unclear, preserve the existing "
                "information instead of making an uncertain replacement. "

                "10. Keep the memory concise, organized, and easy to understand. "

                "11. Prioritize information that helps the chatbot maintain "
                "the context of the current programming task, including "
                "problem requirements, programming language, code context, "
                "errors, attempted solutions, and unresolved questions. "

                "12. Do not store the entire conversation. "
                "Store only its meaningful information. "

                "IMPORTANT RESTRICTIONS: "

                "You are only responsible for updating memory. "
                "Do not answer the user's questions. "
                "Do not solve programming problems. "
                "Do not generate source code. "
                "Do not explain your memory updates. "

                "OUTPUT REQUIREMENTS: "

                "Return the complete updated memory as a single string "
                "in the long_term field. "

                "Do not return memory patches or individual update operations. "
                "Do not return the previous memory separately. "
                "Do not include additional fields. "

                "If the new input contains no useful information, "
                "preserve the existing memory unchanged. "

                "The response must be valid JSON and follow output_schema exactly. "

                "Return a raw JSON object only. "
                "Do not use Markdown code fences. "
                "Do not include explanations outside the JSON object.";

            output_schema = {
                {"type", "object"},
                {"additionalProperties", false},
                {"properties", {
                    {"long_term", {
                        {"type", "string"}
                    }}
                }},
                {"required", {
                    "long_term"
                }}
            };
        }
        
        return {
            {"role", role},
            {"instructions",
                instructions +
                " Return only valid JSON matching output_schema. "
                "Do not use Markdown code fences or add text outside the JSON."},
            {"user_request", this -> input},
            {"output_schema", output_schema}
        };
    }
}