// -[DLWSudokuConfig parseHTTPMask] @ 0x100114c7c
void __cdecl -[DLWSudokuConfig parseHTTPMask](DLWSudokuConfig *self, SEL a2)
{
  void *v3; // x22
  id v4; // x19
  id v5; // x20
  bool v6; // zf
  __int64 v7; // x22
  __int64 v8; // x0
  id v9; // x23
  id v10; // x23
  __CFString *v11; // x22
  id v12; // x23
  __CFString *v13; // x24
  void *v14; // x0
  __int64 v15; // x2
  __int64 v16; // x3
  __int64 v17; // x4
  __int64 v18; // x5
  __int64 v19; // x6
  __int64 v20; // x7
  _BOOL8 v21; // x2
  id v22; // x0
  void *v23; // x24
  id v24; // x0
  void *v25; // x23
  id v26; // x25
  id v27; // x0
  void *v28; // x26
  id v29; // x24
  id v30; // x27
  id v31; // x26
  id v32; // x0
  void *v33; // x27
  id v34; // x25
  id v35; // x28
  void *v36; // x0
  __int64 v37; // x2
  __int64 v38; // x3
  __int64 v39; // x4
  __int64 v40; // x5
  __int64 v41; // x6
  __int64 v42; // x7
  id v43; // x0
  void *v44; // x26
  __int64 v45[6]; // [xsp+0h] [xbp-70h] BYREF

  v3 = objc_msgSend(CFSTR("httpmask"), "caseInsensitiveCompare:", self->_obfs);
  v4 = objc_retainAutoreleasedReturnValue(-[DLWSudokuConfig optionForKey:](self, "optionForKey:", CFSTR("httpmask")));
  v5 = objc_retainAutoreleasedReturnValue(-[DLWSudokuConfig optionForKey:](self, "optionForKey:", CFSTR("http-mask")));
  if ( -[NSString length](self->_obfs, "length") )
    v6 = v3 == 0;
  else
    v6 = 1;
  v7 = v6;
  if ( (objc_opt_respondsToSelector(v5, "boolValue") & 1) != 0 )
    v7 = sub_1001149A0(v5, v7);
  v8 = objc_opt_class(&OBJC_CLASS___NSDictionary);
  if ( (objc_opt_isKindOfClass(v4, v8) & 1) != 0 )
  {
    v9 = objc_retainAutoreleasedReturnValue(-[DLWSudokuConfig httpMaskOptionForKey:](self, "httpMaskOptionForKey:", CFSTR("disable")));
    v7 = (unsigned int)sub_1001149A0(v9, 0) ^ 1;
    objc_release(v9);
  }
  -[DLWSudokuConfig setHttpMaskEnabled:](self, "setHttpMaskEnabled:", v7);
  -[DLWSudokuConfig setValidHTTPMask:](self, "setValidHTTPMask:", 1);
  -[DLWSudokuConfig setHttpMaskMode:](self, "setHttpMaskMode:", 0);
  if ( -[DLWSudokuConfig httpMaskEnabled](self, "httpMaskEnabled") )
  {
    v10 = objc_retainAutoreleasedReturnValue(-[DLWSudokuConfig httpMaskOptionForKey:](self, "httpMaskOptionForKey:", CFSTR("mode")));
    v11 = (__CFString *)objc_retainAutoreleasedReturnValue((id)sub_1001150B8());
    objc_release(v10);
    if ( !-[__CFString length](v11, "length") )
    {
      v12 = objc_retainAutoreleasedReturnValue(-[DLWSudokuConfig optionForKey:](self, "optionForKey:", CFSTR("http-mask-mode")));
      v13 = (__CFString *)objc_retainAutoreleasedReturnValue((id)sub_1001150B8());
      objc_release(v11);
      objc_release(v12);
      v11 = v13;
    }
    if ( !-[__CFString length](v11, "length") )
    {
      objc_release(v11);
      v11 = CFSTR("legacy");
    }
    v14 = -[__CFString UTF8String](objc_retainAutorelease(v11), "UTF8String");
    if ( (unsigned int)wa_sudoku_httpmask_mode_parse(
                         (__int64)v14,
                         &self->_httpMaskMode,
                         v15,
                         v16,
                         v17,
                         v18,
                         v19,
                         v20,
                         v45[0],
                         v45[1]) )
      v21 = !wa_sudoku_httpmask_mode_uses_split_transport(self->_httpMaskMode);
    else
      v21 = 0;
    -[DLWSudokuConfig setValidHTTPMask:](self, "setValidHTTPMask:", v21);
    v22 = objc_retainAutoreleasedReturnValue(-[DLWSudokuConfig httpMaskOptionForKey:](self, "httpMaskOptionForKey:", CFSTR("tls")));
    v23 = v22;
    if ( v22 )
      v24 = objc_retain(v22);
    else
      v24 = objc_retainAutoreleasedReturnValue(-[DLWSudokuConfig optionForKey:](self, "optionForKey:", CFSTR("http-mask-tls")));
    v25 = v24;
    objc_release(v23);
    -[DLWSudokuConfig setHttpMaskTLSEnabled:](self, "setHttpMaskTLSEnabled:", sub_1001149A0(v25, 0));
    v26 = objc_retainAutoreleasedReturnValue(-[DLWSudokuConfig httpMaskOptionForKey:](self, "httpMaskOptionForKey:", CFSTR("host")));
    v27 = objc_retainAutoreleasedReturnValue((id)sub_1001150B8());
    v28 = v27;
    if ( v27 )
    {
      v29 = objc_retain(v27);
    }
    else
    {
      v30 = objc_retainAutoreleasedReturnValue(-[DLWSudokuConfig optionForKey:](self, "optionForKey:", CFSTR("http-mask-host")));
      v29 = objc_retainAutoreleasedReturnValue((id)sub_1001150B8());
      objc_release(v30);
    }
    objc_release(v28);
    objc_release(v26);
    -[DLWSudokuConfig parseHTTPMaskAuthority:](self, "parseHTTPMaskAuthority:", v29);
    v31 = objc_retainAutoreleasedReturnValue(-[DLWSudokuConfig httpMaskOptionForKey:](self, "httpMaskOptionForKey:", CFSTR("path-root")));
    v32 = objc_retainAutoreleasedReturnValue((id)sub_1001150B8());
    v33 = v32;
    if ( v32 )
    {
      v34 = objc_retain(v32);
    }
    else
    {
      v35 = objc_retainAutoreleasedReturnValue(-[DLWSudokuConfig optionForKey:](self, "optionForKey:", CFSTR("path-root")));
      v34 = objc_retainAutoreleasedReturnValue((id)sub_1001150B8());
      objc_release(v35);
    }
    objc_release(v33);
    objc_release(v31);
    if ( objc_msgSend(v34, "length") )
    {
      v36 = objc_msgSend(objc_retainAutorelease(v34), "UTF8String");
      if ( (unsigned int)wa_sudoku_httpmask_normalize_path_root(
                           (__int64)v36,
                           (__int64)v45,
                           v37,
                           v38,
                           v39,
                           v40,
                           v41,
                           v42,
                           0,
                           0,
                           v45[4],
                           (_BYTE *)v45[5]) )
      {
        v43 = objc_alloc((Class)&OBJC_CLASS___NSString);
        v44 = objc_msgSend(v43, "initWithBytes:length:encoding:", v45[2], v45[0], 4);
        -[DLWSudokuConfig setHttpMaskPathRoot:](self, "setHttpMaskPathRoot:", v44);
        objc_release(v44);
      }
      else
      {
        -[DLWSudokuConfig setValidHTTPMask:](self, "setValidHTTPMask:", 0);
      }
      sudoku_buf_free(v45);
    }
    objc_release(v34);
    objc_release(v29);
    objc_release(v25);
    objc_release(v11);
  }
  objc_release(v5);
  objc_release(v4);
}
