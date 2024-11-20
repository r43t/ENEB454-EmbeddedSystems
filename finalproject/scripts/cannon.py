from PIL import Image

def rgb_to_vga_color(r, g, b):
    """
    Convert RGB to VGA color format (0xHHHH)
    Bits 16-11 for RED, 10-5 for GREEN, 4-0 for BLUE
    """
    red = (r >> 3) & 0x1F  # Red 5 bits (16-11)
    green = (g >> 2) & 0x3F  # Green 6 bits (10-5)
    blue = (b >> 3) & 0x1F  # Blue 5 bits (4-0)
    
    return (red << 11) | (green << 5) | blue  # Combine the bits into the VGA color format

def image_to_c_array(image_path):
    """
    Convert an image to a C array of VGA colors with (y, x) indices corresponding to pixel positions.
    """
    img = Image.open(image_path)
    img = img.convert('RGB')  # Ensure the image is in RGB format

    width, height = img.size
    pixel_data = []

    for y in range(height):
        row = []
        for x in range(width):
            r, g, b = img.getpixel((x, y))
            color = rgb_to_vga_color(r, g, b)
            row.append(f"0x{color:04X}")
        pixel_data.append(row)

    return pixel_data

def save_c_array(image_path, output_file):
    """
    Save the C array to a file.
    """
    pixel_data = image_to_c_array(image_path)
    
    with open(output_file, 'w') as f:
        width, height = len(pixel_data[0]), len(pixel_data)
        f.write(f"unsigned short image_data[{height}][{width}] = {{\n")
        for row in pixel_data:
            f.write("    {" + ", ".join(row) + "},\n")
        f.write("};\n")

# Example usage:
pixil_path = 'finalproject/scripts/cannon1.png'  # Path to the input Pixilart file
output_file = 'finalproject/scripts/cannon_image.c'  # Output C file containing the array
save_c_array(pixil_path, output_file)