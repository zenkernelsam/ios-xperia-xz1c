// -[DLWScriptUtilsBridge ungzip:] @ 0x1001028d4
id __cdecl -[DLWScriptUtilsBridge ungzip:](DLWScriptUtilsBridge *self, SEL a2, id a3)
{
  id v3; // x21
  JSContext *v4; // x19
  const OpaqueJSContext *v5; // x20
  JSTypedArrayType TypedArrayType; // w22
  const OpaqueJSValue *v7; // x23
  OpaqueJSValue *v8; // x21
  void *ArrayBufferBytesPtr; // x0
  void *v10; // x22
  size_t ArrayBufferByteLength; // x0
  void *TypedArrayBytesPtr; // x0
  NSData *v13; // x0
  NSData *v14; // x21
  id v15; // x22
  OpaqueJSValue *TypedArray; // x21
  void *v17; // x20
  JSValue *v18; // x20

  v3 = objc_retain(a3);
  v4 = objc_retainAutoreleasedReturnValue(+[JSContext currentContext](&OBJC_CLASS___JSContext, "currentContext"));
  v5 = -[JSContext JSGlobalContextRef](v4, "JSGlobalContextRef");
  TypedArrayType = JSValueGetTypedArrayType(v5, (JSValueRef)objc_msgSend(v3, "JSValueRef"), 0);
  v7 = (const OpaqueJSValue *)objc_msgSend(v3, "JSValueRef");
  objc_release(v3);
  v8 = JSValueToObject(v5, v7, 0);
  if ( TypedArrayType == kJSTypedArrayTypeArrayBuffer )
  {
    ArrayBufferBytesPtr = JSObjectGetArrayBufferBytesPtr(v5, v8, 0);
    if ( ArrayBufferBytesPtr )
    {
      v10 = ArrayBufferBytesPtr;
      ArrayBufferByteLength = JSObjectGetArrayBufferByteLength(v5, v8, 0);
      goto LABEL_6;
    }
LABEL_8:
    v18 = objc_retainAutoreleasedReturnValue(+[JSValue valueWithNullInContext:](&OBJC_CLASS___JSValue, "valueWithNullInContext:", v4));
    goto LABEL_9;
  }
  TypedArrayBytesPtr = JSObjectGetTypedArrayBytesPtr(v5, v8, 0);
  if ( !TypedArrayBytesPtr )
    goto LABEL_8;
  v10 = TypedArrayBytesPtr;
  ArrayBufferByteLength = JSObjectGetTypedArrayByteLength(v5, v8, 0);
LABEL_6:
  v13 = objc_retainAutoreleasedReturnValue(
          +[NSData dataWithBytesNoCopy:length:freeWhenDone:](
            &OBJC_CLASS___NSData,
            "dataWithBytesNoCopy:length:freeWhenDone:",
            v10,
            ArrayBufferByteLength,
            0));
  v14 = v13;
  if ( !v13 )
    goto LABEL_8;
  v15 = objc_retainAutoreleasedReturnValue(-[NSData gzipDecompressed](v13, "gzipDecompressed"));
  objc_release(v14);
  TypedArray = JSObjectMakeTypedArray(v5, kJSTypedArrayTypeUint8Array, (size_t)objc_msgSend(v15, "length"), 0);
  v17 = JSObjectGetTypedArrayBytesPtr(v5, TypedArray, 0);
  memcpy(v17, objc_msgSend(objc_retainAutorelease(v15), "bytes"), (size_t)objc_msgSend(v15, "length"));
  v18 = objc_retainAutoreleasedReturnValue(
          +[JSValue valueWithJSValueRef:inContext:](
            &OBJC_CLASS___JSValue,
            "valueWithJSValueRef:inContext:",
            TypedArray,
            v4));
  objc_release(v15);
LABEL_9:
  objc_release(v4);
  return objc_autoreleaseReturnValue(v18);
}
