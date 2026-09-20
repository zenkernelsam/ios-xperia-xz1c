// -[DLWProxyStream parseLocalData:] @ 0x100196e88
void __cdecl -[DLWProxyStream parseLocalData:](DLWProxyStream *self, SEL a2, id a3)
{
  id v4; // x19

  v4 = objc_retain(a3);
  if ( -[DLWBaseStream type](self, "type") == 3 )
  {
    if ( (-[DLWBaseStream flags](self, "flags") & 2) != 0 )
      -[DLWProxyStream parseScriptHttpApi](self, "parseScriptHttpApi");
    else
      -[DLWProxyStream readLocalData](self, "readLocalData");
  }
  else
  {
    if ( -[DLWScriptStream isRequestScriptEnabled](self, "isRequestScriptEnabled") )
    {
      -[DLWScriptStream scriptStreamWriteRemoteWithData:](self, "scriptStreamWriteRemoteWithData:", v4);
    }
    else
    {
      if ( -[DLWScriptStream isRequestHeaderRequired](self, "isRequestHeaderRequired") )
        -[DLWScriptStream scriptRequestHeaderWithData:](self, "scriptRequestHeaderWithData:", v4);
      -[DLWProxyStream writeRemoteWithData:](self, "writeRemoteWithData:", v4);
    }
    -[DLWProxyStream readLocalData](self, "readLocalData");
    -[DLWProxyStream readRemoteData](self, "readRemoteData");
  }
  objc_release(v4);
}
