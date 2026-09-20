// -[DLWVmessBackend backendWriteData:] @ 0x1000d1414 size=0x9c
id __cdecl -[DLWVmessBackend backendWriteData:](DLWVmessBackend *self, SEL a2, id a3)
{
  id v4; // x19
  id v5; // x0
  void *v6; // x20

  v4 = objc_retain(a3);
  if ( (-[DLWBackend flags](self, "flags") & 0x100) != 0 )
  {
    v6 = 0;
  }
  else
  {
    if ( (-[DLWBackend flags](self, "flags") & 0x400) != 0 )
    {
      v5 = objc_retain(v4);
    }
    else if ( (-[DLWBackend flags](self, "flags") & 0x40) != 0 )
    {
      v5 = objc_retainAutoreleasedReturnValue(-[DLWVmessBackend backendWriteVlessData:](self, "backendWriteVlessData:", v4));
    }
    else
    {
      v5 = objc_retainAutoreleasedReturnValue(-[DLWVmessBackend backendWriteVmessData:](self, "backendWriteVmessData:", v4));
    }
    v6 = v5;
  }
  objc_release(v4);
  return objc_autoreleaseReturnValue(v6);
}