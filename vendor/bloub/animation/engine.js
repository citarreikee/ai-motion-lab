import { DEFAULT_EXPRESSION, resolveExpression } from "../catalog/expressions.js";
                                                                 
import { DEFAULT_SHAPE, shapeSource } from "../catalog/shapes.js";
                                                       
                                           
import { fitShape } from "../geometry/shape.js";
                                                           
import { NATURAL_LOOK } from "../states/gaze.js";
                                              
import { DEFAULT_STATE, resolveAction, resolveState } from "../states/index.js";
                                                                  
import { checkFields, checkNumber } from "../validation.js";
import { createPlaybackEngine } from "./playback.js";

                         
                                          
                     
                                                                  
                     
                                                               
                         
                                                                              
               
 

/** All times are in seconds on a monotonic clock owned by the caller. */
                        
                                                          
                                              
                                                                        
                                                                        
                                                 
                                                    
                                                                                    
                                      
                                                                                                                     
                                               
                                                                               
                                            
 

function checkFace(value                 ) {
  const face = resolveExpression(value);
  if (!face) {
    throw new TypeError("Expected an expression ID or a face with gaze, gap and two eyes");
  }
  return face;
}

function createEngine(options                = {})               {
  checkFields(options, ["state", "face", "shape", "now"], "engine");
  const {
    state = DEFAULT_STATE,
    shape = DEFAULT_SHAPE,
    face = DEFAULT_EXPRESSION,
    now = 0,
  } = options;
  let sampledAt = checkNumber(now, "time");
  const engine = createPlaybackEngine({
    state: resolveState(state),
    face: checkFace(face),
    shape: fitShape(shapeSource(shape)),
    now,
  });

  // A headless clock keeps its last input until the next setLevel call.
  let level                    ;
  return {
    setState: (value, time) =>
      engine.setState(resolveState(value), checkNumber(time, "time"), level),
    play(id, time, direction) {
      engine.play(resolveAction(id, direction), checkNumber(time, "time"), direction);
    },
    setShape: (value, time) =>
      engine.setShape(fitShape(shapeSource(value)), checkNumber(time, "time")),
    setFace: (value, time) => engine.setFace(checkFace(value), checkNumber(time, "time")),
    setLook(fields = {}) {
      checkFields(fields, Object.keys(NATURAL_LOOK), "look");
      const look = { ...NATURAL_LOOK, ...fields };
      checkNumber(look.yaw, "yaw");
      checkNumber(look.pitch, "pitch");
      checkNumber(look.spin, "spin");
      checkNumber(look.mix, "mix", 0, 1);
      checkNumber(look.wander, "wander", 0, 1);
      checkNumber(look.blink, "blink", 0, 1);
      engine.setLook(look);
    },
    setLevel(value, time = sampledAt) {
      if (value !== undefined) {
        checkNumber(value, "level", 0, 1);
      }
      engine.setLevel(value, checkNumber(time, "time"));
      level = value;
    },
    sample(time, size) {
      if (size !== undefined) {
        checkNumber(size, "size", Number.MIN_VALUE);
      }
      sampledAt = checkNumber(time, "time");
      return engine.sample(time, size);
    },
  };
}

export { createEngine };
                                            
