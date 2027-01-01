# The prompts and the clean-up of answers, without a model.
rty_unit_test(llama_prompt)
target_sources(test_llama_prompt PRIVATE ../prompt.cpp)
target_include_directories(test_llama_prompt PRIVATE ..)
