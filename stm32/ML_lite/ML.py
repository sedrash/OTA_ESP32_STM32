# The script trains a convolutional neural network (CNN) on a flower dataset,
# then exports the trained model in different formats for deployment on edge devices.

import tensorflow as tf
import os
import matplotlib.pyplot as plt

# === 1. Download and Prepare the Dataset ===
# The script starts by downloading a compressed flower photo dataset from a Google storage URL.
print("=== 1. Downloading the dataset ===")
image_path = tf.keras.utils.get_file(
    'flower_photos.tgz',
    'https://storage.googleapis.com/download.tensorflow.org/example_images/flower_photos.tgz',
    extract=True)
# The extracted directory path is stored.
image_path = os.path.join(os.path.dirname(image_path), 'flower_photos')

# Define parameters for image processing and batching
IMG_SIZE = (96, 96)  # Smaller size to reduce memory/flash usage on a microcontroller
BATCH_SIZE = 32

# Load the training dataset from the directory.
# `image_dataset_from_directory` is a utility to load images from a folder structure,
# where subfolders correspond to class labels.
train_ds = tf.keras.utils.image_dataset_from_directory(
    image_path,
    validation_split=0.2,  # 80% of data for training
    subset="training",
    seed=123,  # Ensures the same split every time for reproducibility
    image_size=IMG_SIZE,
    batch_size=BATCH_SIZE)

# Load the validation dataset (20% of the data)
val_ds = tf.keras.utils.image_dataset_from_directory(
    image_path,
    validation_split=0.2,
    subset="validation",
    seed=123,
    image_size=IMG_SIZE,
    batch_size=BATCH_SIZE)

# Get the class names (e.g., 'daisy', 'dandelion') from the dataset structure.
class_names = train_ds.class_names

# Optimize the data loading pipeline using `prefetch`.
# This overlaps data preprocessing with model execution, improving training speed.
train_ds = train_ds.prefetch(tf.data.AUTOTUNE)
val_ds = val_ds.prefetch(tf.data.AUTOTUNE)

# === 2. Build the Compact Model ===
# A simple Sequential model is defined, suitable for image classification.
print("=== 2. Building the compact model ===")
model = tf.keras.Sequential([
    # Rescale pixel values from [0, 255] to [0, 1] for better model performance.
    tf.keras.layers.Rescaling(1./255, input_shape=(IMG_SIZE[0], IMG_SIZE[1], 3)),
    # Convolutional layers to extract features from the images.
    tf.keras.layers.Conv2D(16, 3, activation='relu'),
    tf.keras.layers.MaxPooling2D(),
    tf.keras.layers.Conv2D(32, 3, activation='relu'),
    tf.keras.layers.MaxPooling2D(),
    tf.keras.layers.Conv2D(64, 3, activation='relu'),
    # `GlobalAveragePooling2D` efficiently flattens the feature maps.
    tf.keras.layers.GlobalAveragePooling2D(),
    # Dense layers for classification.
    tf.keras.layers.Dense(32, activation='relu'),
    # The final Dense layer outputs probabilities for each class using a `softmax` activation.
    tf.keras.layers.Dense(len(class_names), activation='softmax')
])

# Compile the model with an optimizer, loss function, and metrics.
model.compile(
    optimizer='adam',
    loss='sparse_categorical_crossentropy', # Used for integer-based labels
    metrics=['accuracy'])

# === 3. Quick Training ===
# The model is trained on the dataset.
print("=== 3. Training ===")
model.fit(train_ds, validation_data=val_ds, epochs=5)

# === 4. Export to SavedModel ===
# The trained model is saved in the TensorFlow SavedModel format, a standard for deployment.
print("=== 4. Exporting as SavedModel ===")
saved_model_dir = './saved_model_small'
model.save(saved_model_dir, save_format='tf')

# === 5. TFLite float32 Conversion ===
# The SavedModel is converted to a TFLite format for use on embedded devices.
print("=== 5. TFLite float32 Conversion ===")
converter = tf.lite.TFLiteConverter.from_saved_model(saved_model_dir)
converter.optimizations = []
converter.target_spec.supported_types = [tf.float32] # Keep full floating-point precision
tflite_model = converter.convert()

# The converted model is written to a file.
with open("model_small_float32.tflite", "wb") as f:
    f.write(tflite_model)

print("Float32 model saved: model_small_float32.tflite")

# === 6. TFLite float16 Conversion (Optional) ===
# The model is converted again, this time with half-precision floating-point numbers.
print("=== 6. TFLite float16 Conversion ===")
converter.target_spec.supported_types = [tf.float16] # Reduce model size and improve speed on some hardware
tflite_model_fp16 = converter.convert()

with open("model_small_float16.tflite", "wb") as f:
    f.write(tflite_model_fp16)

print("Float16 model saved: model_small_float16.tflite")

# === Visualizing the images ===
# This part of the code visualizes a sample of the images from the dataset.
print("=== Visualizing dataset images ===")

# Create a mapping from integer labels to human-readable class names.
class_names_map = {i: name for i, name in enumerate(class_names)}

# Plot a figure to display the images.
plt.figure(figsize=(10, 10))
# `train_ds.take(1)` takes a single batch of images from the dataset.
for images, labels in train_ds.take(1):
    for i in range(9):
        # Create a subplot for each image.
        ax = plt.subplot(3, 3, i + 1)
        # Display the image. `astype("uint8")` is needed to correctly show the image.
        plt.imshow(images[i].numpy().astype("uint8"))
        # Set the title to the predicted class name.
        plt.title(class_names_map[labels[i].numpy()])
        plt.axis("off")
# Display the plot window.
plt.show()

print("Visualization complete. Continuing with training...")