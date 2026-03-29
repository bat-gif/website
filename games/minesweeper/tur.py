import svgwrite
import sys
from math import sin, cos, radians

# direction_vector gives us current direction.
# It is a unit vector

direction_vector = complex(0,1)

# current_post gives us the current position
current_pos = complex(0,0)

pen_up = False

def parse(inp, out):
        global pen_up
        with open(inp) as f:
            lines =f.readlines()
            dwg = svgwrite.Drawing(out, (1000, 1000))
            dwg.add(dwg.rect((0,0), (1000,1000), fill=svgwrite.rgb(255,255,255)))
            for line in lines:
                line = line.strip().split(" ")
                comm =""
                val = 0
                if len(line) == 2:
                    comm, val = line
                else:
                    comm = line[0]
                val = int(val)
                prev_pos = current_pos
                if comm == "FD":
                    go_to_point(-val)
                elif comm == "BK":
                    go_to_point(+val)
                elif comm =="LT":
                    rotate(radians(val))
                    continue
                elif comm == "RT":
                    rotate(-radians(val))
                    continue
                elif comm == "PU":
                    print("Pen up")
                    pen_up = True
                    continue
                elif comm == "PD":
                    print("Pen down")
                    pen_up = False
                    continue
                else:
                    print("Unknown command %s, ignoring"%comm)
                if not pen_up:
                    print("Drawing")
                    dwg.add(dwg.line((prev_pos.real + 500, 500 + prev_pos.imag), 
                                    (current_pos.real + 500, 500 + current_pos.imag), 
                                        stroke=svgwrite.rgb(255, 0, 0)))
                else:
                    print("Not drawing")
        dwg.save()

# Rotating any vector through an angle x is equivalent to
# multiplying by cos x + i sin x
# if x is negative, it results in a clockwise rotation (RT)
# if x is positve, it results in an anticlockwise rotation (LT)                 
def rotate(angle):
    global direction_vector
    direction_vector *= complex(round(cos(angle),5), -round(sin(angle),5))
    print("Rotating to ", direction_vector)

# To move the current position is as easy as
# multiplying the unit vector with the distance and adding with current position
def go_to_point(distance):
    global direction_vector, current_pos
    current_pos += direction_vector * distance
    print("Moving to: ", current_pos)


inp = sys.argv[1]
out = sys.argv[2]

parse(inp, out)
