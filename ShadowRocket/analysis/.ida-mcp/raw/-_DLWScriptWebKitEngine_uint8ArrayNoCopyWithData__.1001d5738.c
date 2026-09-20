// -[DLWScriptWebKitEngine uint8ArrayNoCopyWithData:] @ 0x1001d5738
id __cdecl -[DLWScriptWebKitEngine uint8ArrayNoCopyWithData:](DLWScriptWebKitEngine *self, SEL a2, id a3)
{
  return objc_msgSend(a3, "base64EncodedStringWithOptions:", 0);
}
