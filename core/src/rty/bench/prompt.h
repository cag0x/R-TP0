#pragma once
/// @file
/// The prompt file of r-tp0-bench's second step (`--text-prompt`): the whole prompt, the model's own markers included.
#include <deque>
#include <string>

namespace rty::bench {

/// @addtogroup bench
/// @{

/// A sentence that was answered before, given to the model as context.
struct Turn {
    std::string text;    ///< what was said
    std::string answer;  ///< what the model made of it
};

/// A prompt with gaps. `{text}` is the sentence. What stands between `{each}` and `{/each}` is repeated for every
/// sentence before it, oldest first, with that sentence as `{text}` and its answer as `{answer}`. What stands between
/// `{before}` and `{/before}`, around that, is left out when there is no sentence before:
///
/// ```
/// <|im_start|>user
/// {before}Earlier sentences and their translations:
/// {each}{text} = {answer}
/// {/each}
/// {/before}Translate into English: {text}<|im_end|>
/// <|im_start|>assistant
///
/// ```
///
/// Everything else goes to the model as it is, line breaks too, except the file's last one: editors add it.
class Prompt {
public:
    /// Reads a prompt file's text.
    /// @param file The text, UTF-8; Windows line ends count as `\n`.
    /// @param why Gets what's wrong, on failure.
    /// @return False if it has no `{text}`, or a gap where it can't be.
    bool parse(std::string file, std::string& why);
    /// The prompt for a sentence.
    /// @param before The sentences before it, oldest first.
    /// @param text The sentence.
    /// @return The whole prompt.
    std::string fill(const std::deque<Turn>& before, const std::string& text) const;

private:
    std::string head_;   ///< up to `{before}`, or to `{each}` without it
    std::string open_;   ///< from `{before}` to `{each}`
    std::string each_;   ///< from `{each}` to `{/each}`
    std::string close_;  ///< from `{/each}` to `{/before}`
    std::string tail_;   ///< the rest
};

/// @}

}  // namespace rty::bench
