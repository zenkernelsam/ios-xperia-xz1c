// -[DLWChainTransport uuid] @ 0x10002b1b8
id __cdecl -[DLWChainTransport uuid](DLWChainTransport *self, SEL a2)
{
  DLWChainSocket *v2; // x19
  id v3; // x20

  v2 = objc_retainAutoreleasedReturnValue(-[DLWChainTransport chainSocket](self, "chainSocket"));
  v3 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket uuid](v2, "uuid"));
  objc_release(v2);
  return objc_autoreleaseReturnValue(v3);
}
