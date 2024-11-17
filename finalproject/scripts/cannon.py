from PIL import Image

# Load the .pixil file as an image (if compatible) or convert it to a standard format
image_path = "C:\Users\retae\Pictures\cannon.pixil"  # Replace with your actual file path
image = Image.open(image_path).convert("RGB")  # Convert to RGB to access color values easily

# Resize the image to match VGA display resolution, e.g., 320x240
# vga_width, vga_height = 320, 240
# image = image.resize((vga_width, vga_height), Image.ANTIALIAS)

# Get pixel data
pixels = image.load()

for y in range(height):
   for x in range(width):
      r, g, b = pixels[x, y]
      
      # Convert RGB to the display's color format (e.g., 5 bits red, 6 bits green, 5 bits blue)
      vga_color = ((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3)
      
      # Plot the pixel on the VGA display at (x, y) with the computed color
      vga_driver.plot_pixel(x, y, vga_color)