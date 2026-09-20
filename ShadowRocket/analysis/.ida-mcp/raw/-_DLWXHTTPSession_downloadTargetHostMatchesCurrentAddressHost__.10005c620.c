// -[DLWXHTTPSession downloadTargetHostMatchesCurrentAddressHost:] @ 0x10005c620 size=0xa4
bool __cdecl -[DLWXHTTPSession downloadTargetHostMatchesCurrentAddressHost:](DLWXHTTPSession *self, SEL a2, id a3)
{
  id v4; // x19
  DLWServer *v5; // x21
  id v6; // x20
  bool v7; // w21

  v4 = objc_retain(a3);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession server](self, "server"));
  v6 = objc_retainAutoreleasedReturnValue(-[DLWServer finalHost](v5, "finalHost"));
  objc_release(v5);
  v7 = objc_msgSend(v4, "length") && objc_msgSend(v6, "length") && objc_msgSend(v4, "caseInsensitiveCompare:", v6) == 0;
  objc_release(v6);
  objc_release(v4);
  return v7;
}