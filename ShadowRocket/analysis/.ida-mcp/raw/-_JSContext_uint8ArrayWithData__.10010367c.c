// -[JSContext uint8ArrayWithData:] @ 0x10010367c
id __cdecl -[JSContext uint8ArrayWithData:](JSContext *self, SEL a2, id a3)
{
  id v4; // x20
  OpaqueJSContext *v5; // x21
  OpaqueJSValue *TypedArray; // x22
  void *TypedArrayBytesPtr; // x21
  const void *v8; // x23
  void *v9; // x24

  v4 = objc_retain(a3);
  v5 = -[JSContext JSGlobalContextRef](self, "JSGlobalContextRef");
  TypedArray = JSObjectMakeTypedArray(v5, kJSTypedArrayTypeUint8Array, (size_t)objc_msgSend(v4, "length"), 0);
  TypedArrayBytesPtr = JSObjectGetTypedArrayBytesPtr(v5, TypedArray, 0);
  v8 = objc_msgSend(objc_retainAutorelease(v4), "bytes");
  v9 = objc_msgSend(v4, "length");
  objc_release(v4);
  memcpy(TypedArrayBytesPtr, v8, (size_t)v9);
  return +[JSValue valueWithJSValueRef:inContext:](
           &OBJC_CLASS___JSValue,
           "valueWithJSValueRef:inContext:",
           TypedArray,
           self);
}
