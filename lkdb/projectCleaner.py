import re

def remove_comments(file_path):
    with open(file_path, 'r') as file:
        code = file.read()

    # Remove single-line comments
    code = re.sub(r'//.*', '', code)

    # Remove multi-line comments
    code = re.sub(r'/\*.*?\*/', '', code, flags=re.DOTALL)

    # Remove extra blank lines
    code = re.sub(r'\n\s*\n', '\n', code)

    with open(file_path, 'w') as file:
        file.write(code)

# Specify the file path
file_path = r'd:\Coding\Project\personal_database\lkdb\main.c'
remove_comments(file_path)