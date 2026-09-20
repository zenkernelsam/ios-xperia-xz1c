// -[DLWProxyStream proxyShareSocks5AuthIsValid:] @ 0x100193ea8
bool __cdecl -[DLWProxyStream proxyShareSocks5AuthIsValid:](DLWProxyStream *self, SEL a2, id a3)
{
  id v4; // x19
  DLWProxyStreamDelegate *v5; // x21
  void *v6; // x20
  _BYTE *v7; // x21
  char *v8; // x22
  bool v9; // w21

  v4 = objc_retain(a3);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWProxyStream delegate](self, "delegate"));
  v6 = objc_retainAutoreleasedReturnValue(-[DLWProxyStreamDelegate proxyShareSocks5CredentialToken](v5, "proxyShareSocks5CredentialToken"));
  objc_release(v5);
  v9 = objc_msgSend(v6, "length")
    && (v7 = objc_msgSend(objc_retainAutorelease(v4), "bytes"),
        v8 = (char *)objc_msgSend(v4, "length"),
        v8 >= (char *)objc_msgSend(v6, "length") + 1)
    && *v7 == 1
    && memcmp(v7 + 1, objc_msgSend(objc_retainAutorelease(v6), "bytes"), (size_t)objc_msgSend(v6, "length")) == 0;
  objc_release(v6);
  objc_release(v4);
  return v9;
}
