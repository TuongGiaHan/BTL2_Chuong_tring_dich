# Semantic analyzer unit test

Run `make check-semantic` from the project root. The test constructs AST nodes directly, so it can be compiled and executed even when Flex/Bison are not installed. It verifies nested-scope shadowing and multiple semantic error detection.
