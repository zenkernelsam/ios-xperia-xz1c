// +[NSMutableURLRequest dlw_requestWithURL:] @ 0x10001e5d8
id __cdecl +[NSMutableURLRequest dlw_requestWithURL:](id a1, SEL a2, id a3)
{
  id v3; // x20
  id v4; // x19
  void *v5; // x21

  v3 = objc_retain(a3);
  v4 = objc_retainAutoreleasedReturnValue(+[NSMutableURLRequest dlw_requestWithURL:](&OBJC_CLASS___NSMutableURLRequest, "dlw_requestWithURL:", v3));
  v5 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "host"));
  objc_release(v3);
  LODWORD(v3) = (unsigned int)objc_msgSend(v5, "hasSuffix:", CFSTR(".githubusercontent.com"));
  objc_release(v5);
  if ( (_DWORD)v3 )
    objc_msgSend(v4, "setValue:forHTTPHeaderField:", CFSTR("en-US,en;q=0.9"), CFSTR("Accept-Language"));
  return objc_autoreleaseReturnValue(v4);
}
