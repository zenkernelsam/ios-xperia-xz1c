// -[JSContext dataWithTypedArray:] @ 0x10010356c
id __cdecl -[JSContext dataWithTypedArray:](JSContext *self, SEL a2, id a3)
{
  id v4; // x20
  OpaqueJSContext *v5; // x19
  JSTypedArrayType TypedArrayType; // w21
  const OpaqueJSValue *v7; // x22
  OpaqueJSValue *v8; // x20
  void *ArrayBufferBytesPtr; // x0
  void *v10; // x21
  size_t ArrayBufferByteLength; // x0
  void *TypedArrayBytesPtr; // x0
  NSData *v13; // x0

  v4 = objc_retain(a3);
  v5 = -[JSContext JSGlobalContextRef](self, "JSGlobalContextRef");
  TypedArrayType = JSValueGetTypedArrayType(v5, (JSValueRef)objc_msgSend(v4, "JSValueRef"), 0);
  v7 = (const OpaqueJSValue *)objc_msgSend(v4, "JSValueRef");
  objc_release(v4);
  v8 = JSValueToObject(v5, v7, 0);
  if ( TypedArrayType == kJSTypedArrayTypeArrayBuffer
    && (ArrayBufferBytesPtr = JSObjectGetArrayBufferBytesPtr(v5, v8, 0)) != 0 )
  {
    v10 = ArrayBufferBytesPtr;
    ArrayBufferByteLength = JSObjectGetArrayBufferByteLength(v5, v8, 0);
  }
  else
  {
    TypedArrayBytesPtr = JSObjectGetTypedArrayBytesPtr(v5, v8, 0);
    if ( !TypedArrayBytesPtr )
    {
      v13 = objc_retainAutoreleasedReturnValue(+[NSData data](&OBJC_CLASS___NSData, "data"));
      return objc_autoreleaseReturnValue(v13);
    }
    v10 = TypedArrayBytesPtr;
    ArrayBufferByteLength = JSObjectGetTypedArrayByteLength(v5, v8, 0);
  }
  v13 = objc_retainAutoreleasedReturnValue(+[NSData dataWithBytes:length:](&OBJC_CLASS___NSData, "dataWithBytes:length:", v10, ArrayBufferByteLength));
  return objc_autoreleaseReturnValue(v13);
}
