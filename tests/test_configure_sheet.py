import pytest
from conftest import error_code

ARGS={'document_id':'doc-1','format':'A4','orientation':'portrait','layout_style':'standard','scale':0.5,'view_position':{'x':20,'y':30}}

def test_sheet_and_view(call,doc):
    doc['view'].update(scale=0.5,position=ARGS['view_position'])
    result={'document_id':'doc-1','sheet':doc['sheet'],'view':doc['view']}
    reply,calls=call('configure_sheet',ARGS,result)
    assert reply['structuredContent']['view']['scale']==0.5
    assert calls[-1]['arguments']==ARGS

def test_fragment(call,doc):
    doc.update(kind='fragment',sheet=None)
    reply,calls=call('configure_sheet',ARGS)
    assert error_code(reply)=='DOCUMENT_TYPE_MISMATCH'
    assert not calls

@pytest.mark.parametrize('scale',[0,-1,None])
def test_bad_scale(call,scale):
    reply,calls=call('configure_sheet',{**ARGS,'scale':scale})
    assert error_code(reply)=='INVALID_ARGUMENT'
    assert not calls
