import pytest
from conftest import error_code

ARGS={'document_id':'doc-1','center':{'x':25,'y':30},'radius':5,'line_style':'center'}
RESULT={'document_id':'doc-1','objects':[{'object_id':'circle-1','type':'circle','geometry':{'center':{'x':25,'y':30},'radius':5},'line_style':'center'}]}

def test_circle(call):
    reply,calls=call('draw_circle',ARGS,RESULT)
    assert reply['structuredContent']==RESULT
    assert calls[-1]['arguments']==ARGS

@pytest.mark.parametrize('radius',[0,-1,None])
def test_invalid_radius(call,radius):
    reply,calls=call('draw_circle',{**ARGS,'radius':radius})
    assert error_code(reply)=='INVALID_ARGUMENT'
    assert not calls

def test_invalid_coordinates(call):
    reply,calls=call('draw_circle',{**ARGS,'center':{'x':None,'y':3}})
    assert error_code(reply)=='INVALID_ARGUMENT'
    assert not calls

def test_sdk_failure(call):
    reply,_=call('draw_circle',ARGS,setup={'errors':{'draw_circle':{'code':'DRAW_FAILED'}}})
    assert error_code(reply)=='DRAW_FAILED'

def test_readonly(call,doc):
    doc['read_only']=True
    reply,calls=call('draw_circle',ARGS)
    assert error_code(reply)=='READ_ONLY'
    assert not calls

def test_empty_adapter_result(call):
    reply,_=call('draw_circle',ARGS,{'document_id':'doc-1','objects':[]})
    assert error_code(reply)=='ADAPTER_ERROR'
