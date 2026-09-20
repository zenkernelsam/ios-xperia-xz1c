// -[JSContext uint8ArrayNoCopyWithData:] @ 0x100103738
id __cdecl -[JSContext uint8ArrayNoCopyWithData:](JSContext *self, SEL a2, id a3)
{
  id v4; // x20
  OpaqueJSContext *v5; // x21
  const __CFData *v6; // x20
  UInt8 *BytePtr; // x22
  size_t Length; // x0
  JSObjectRef TypedArrayWithBytesNoCopy; // x21

  v4 = objc_retain(a3);
  v5 = -[JSContext JSGlobalContextRef](self, "JSGlobalContextRef");
  v6 = (const __CFData *)objc_retain(v4);
  BytePtr = (UInt8 *)CFDataGetBytePtr(v6);
  Length = CFDataGetLength(v6);
  TypedArrayWithBytesNoCopy = JSObjectMakeTypedArrayWithBytesNoCopy(
                                v5,
                                kJSTypedArrayTypeUint8Array,
                                BytePtr,
                                Length,
                                (JSTypedArrayBytesDeallocator)sub_1001037D0,
                                v6,
                                0);
  objc_release(v6);
  return +[JSValue valueWithJSValueRef:inContext:](
           &OBJC_CLASS___JSValue,
           "valueWithJSValueRef:inContext:",
           TypedArrayWithBytesNoCopy,
           self);
}
