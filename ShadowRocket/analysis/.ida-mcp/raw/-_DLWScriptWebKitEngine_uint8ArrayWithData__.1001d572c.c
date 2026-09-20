// -[DLWScriptWebKitEngine uint8ArrayWithData:] @ 0x1001d572c
id __cdecl -[DLWScriptWebKitEngine uint8ArrayWithData:](DLWScriptWebKitEngine *self, SEL a2, id a3)
{
  return objc_msgSend(a3, "base64EncodedStringWithOptions:", 0);
}
