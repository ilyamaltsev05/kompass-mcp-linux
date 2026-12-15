import base64
import struct
import zlib
import pytest
from conftest import error_code

ARGS={'document_id':'doc-1','format':'png','width':2,'height':1,'dpi':96,'background':'transparent'}

def png():
    def chunk(kind,data):
        return struct.pack('!I',len(data))+kind+data+struct.pack('!I',zlib.crc32(kind+data))
    raw=b'\x89PNG\r\n\x1a\n'+chunk(b'IHDR',struct.pack('!IIBBBBB',2,1,8,6,0,0,0))+chunk(b'IDAT',zlib.compress(b'\x00'+b'\xff\x00\x00\xff'*2))+chunk(b'IEND',b'')
    return base64.b64encode(raw).decode()

def result():
    return {'document_id':'doc-1','format':'png','mime_type':'image/png','width':2,'height':1,'path':None,'data':png()}

def test_image_content(call):
    reply,calls=call('export_drawing',ARGS,result())
    image=next(c for c in reply['content'] if c['type']=='image')
    assert image['mimeType']=='image/png'
    assert base64.b64decode(image['data']).startswith(b'\x89PNG')
    assert 'data' not in reply['structuredContent']
    assert calls[-1]['arguments']['background']=='transparent'

@pytest.mark.parametrize('format',['pdf','jpeg'])
def test_unsupported_format(call,format):
    reply,calls=call('export_drawing',{**ARGS,'format':format})
    assert error_code(reply)=='INVALID_ARGUMENT'
    assert not calls

@pytest.mark.parametrize('data',['','not-base64','aGVsbG8='])
def test_bad_export_payload(call,data):
    reply,_=call('export_drawing',ARGS,{**result(),'data':data})
    assert error_code(reply)=='EXPORT_FAILED'

def test_corrupt_png_crc(call):
    raw=bytearray(base64.b64decode(png())); raw[30]^=1
    reply,_=call('export_drawing',ARGS,{**result(),'data':base64.b64encode(raw).decode()})
    assert error_code(reply)=='EXPORT_FAILED'

def test_export_sdk_error(call):
    reply,_=call('export_drawing',ARGS,setup={'errors':{'export_drawing':{'code':'EXPORT_FAILED'}}})
    assert error_code(reply)=='EXPORT_FAILED'

def test_no_empty_success(call):
    reply,_=call('export_drawing',ARGS,{})
    assert error_code(reply)=='EXPORT_FAILED'

def test_pixel_limit(call):
    reply,calls=call('export_drawing',{**ARGS,'width':8192,'height':8192})
    assert error_code(reply)=='INVALID_ARGUMENT'
    assert not calls
