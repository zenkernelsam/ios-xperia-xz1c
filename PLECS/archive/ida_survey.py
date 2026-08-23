import idaapi, idc, idautils, ida_segment

def survey():
    return {
        "input": idaapi.get_input_file_path(),
        "ready": idaapi.auto_is_ok(),
        "imagebase": hex(idaapi.get_imagebase()),
    }

result = survey()
