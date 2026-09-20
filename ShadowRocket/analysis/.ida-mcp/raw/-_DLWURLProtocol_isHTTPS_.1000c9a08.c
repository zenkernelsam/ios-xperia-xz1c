// -[DLWURLProtocol isHTTPS] @ 0x1000c9a08
bool __cdecl -[DLWURLProtocol isHTTPS](DLWURLProtocol *self, SEL a2)
{
  void *v2; // x19
  void *v3; // x20
  void *v4; // x21
  void *v5; // x22
  unsigned __int8 v6; // w23

  v2 = objc_retainAutoreleasedReturnValue(-[DLWURLProtocol request](self, "request"));
  v3 = objc_retainAutoreleasedReturnValue(objc_msgSend(v2, "URL"));
  v4 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "scheme"));
  v5 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "lowercaseString"));
  v6 = (unsigned __int8)objc_msgSend(v5, "isEqualToString:", CFSTR("https"));
  objc_release(v5);
  objc_release(v4);
  objc_release(v3);
  objc_release(v2);
  return v6;
}
