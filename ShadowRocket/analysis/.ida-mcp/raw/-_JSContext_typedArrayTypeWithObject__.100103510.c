// -[JSContext typedArrayTypeWithObject:] @ 0x100103510
int __cdecl -[JSContext typedArrayTypeWithObject:](JSContext *self, SEL a2, id a3)
{
  id v4; // x20
  OpaqueJSContext *v5; // x19
  const OpaqueJSValue *v6; // x21

  v4 = objc_retain(a3);
  v5 = -[JSContext JSGlobalContextRef](self, "JSGlobalContextRef");
  v6 = (const OpaqueJSValue *)objc_msgSend(v4, "JSValueRef");
  objc_release(v4);
  return JSValueGetTypedArrayType(v5, v6, 0);
}
