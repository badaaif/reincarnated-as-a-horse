from PIL import Image
import numpy as np
from scipy.ndimage import distance_transform_edt, binary_erosion, binary_fill_holes

a = np.array(Image.open("coat.png"))[:, :, :3]
m = binary_erosion(binary_fill_holes(a[:, :, 1] < 170), iterations=4)
np.save(
    "uv.npy", distance_transform_edt(~m, return_distances=False, return_indices=True)
)
