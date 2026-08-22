import idaapi

def check():
    return {"input": idaapi.get_input_file_path(),
            "ready": idaapi.auto_is_ok()}

result = check()
