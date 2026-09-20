// -[DLWSudokuBackend unwrapHTTPData:state:] @ 0x100113c7c size=0x114
id __cdecl -[DLWSudokuBackend unwrapHTTPData:state:](DLWSudokuBackend *self, SEL a2, id a3, signed __int64 *a4)
{
  id v6; // x19
  DLWSudokuConfig *v7; // x22
  DLWSudokuConfig *v8; // x23
  unsigned int v9; // w24
  unsigned int v10; // w24
  id v11; // x23
  id v12; // x22
  id v14; // [xsp+8h] [xbp-38h] BYREF

  v6 = objc_retain(a3);
  *a4 = 0;
  v7 = objc_retainAutoreleasedReturnValue(-[DLWSudokuBackend config](self, "config"));
  if ( !-[DLWSudokuConfig httpMaskEnabled](v7, "httpMaskEnabled") )
  {
    objc_release(v7);
    goto LABEL_7;
  }
  v8 = objc_retainAutoreleasedReturnValue(-[DLWSudokuBackend config](self, "config"));
  v9 = -[DLWSudokuConfig httpMaskMode](v8, "httpMaskMode");
  objc_release(v8);
  objc_release(v7);
  if ( !v9 )
  {
LABEL_7:
    v12 = objc_retain(v6);
    goto LABEL_8;
  }
  -[DLWSudokuBackend appendHTTPTransportData:](self, "appendHTTPTransportData:", v6);
  v14 = 0;
  v10 = -[DLWSudokuBackend consumeHTTPResponseHeaderAppendingTo:state:](
          self,
          "consumeHTTPResponseHeaderAppendingTo:state:",
          &v14,
          a4);
  v11 = objc_retain(v14);
  v12 = 0;
  if ( v10 )
    v12 = objc_retainAutoreleasedReturnValue(
            -[DLWSudokuBackend decodeWebSocketFramesAppendingTo:state:](
              self,
              "decodeWebSocketFramesAppendingTo:state:",
              v11,
              a4));
  objc_release(v11);
LABEL_8:
  objc_release(v6);
  return objc_autoreleaseReturnValue(v12);
}