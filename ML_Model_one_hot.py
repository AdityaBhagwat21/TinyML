import pandas as pd 
import tensorflow as tf
from sklearn.preprocessing import LabelEncoder
from sklearn.model_selection import train_test_split
from tensorflow.keras.models import Sequential
from tensorflow.keras.layers import Dense, Input
from tensorflow.keras.utils import to_categorical

# ------------------------------------------------------------
# 1. Load dataset with correct column order  
# ------------------------------------------------------------
df = pd.read_csv("Oil_Dataset_OneHot.csv")  # Replace with your actual file path

# ------------------------------------------------------------
# 2. Select input features (in correct order) and target label
# ------------------------------------------------------------
feature_cols = [
    "coconut", "groundnut", "mustard", "soybean", "sunflower",  
    "R", "G", "B", "Temp_C"
    
]

X = df[feature_cols].values
y = df["Condition"].values

# ------------------------------------------------------------
# 3. Encode target labels (e.g., fresh, used_once → integers)
# ------------------------------------------------------------
le = LabelEncoder()
y_encoded = le.fit_transform(y)
y_categorical = to_categorical(y_encoded)

# ------------------------------------------------------------
# 4. Split into training and test sets
# ------------------------------------------------------------
X_train, X_test, y_train, y_test = train_test_split(
    X, y_categorical, test_size=0.2, random_state=42
)

# ------------------------------------------------------------
# 5. Define the neural network model
# ------------------------------------------------------------
model = Sequential([
    Input(shape=(9,)),                  # 9 input features
    Dense(32, activation='relu'),
    Dense(16, activation='relu'),
    Dense(4, activation='softmax')     # 4 output classes
])

model.compile(
    optimizer='adam',
    loss='categorical_crossentropy',
    metrics=['accuracy']
)

# ------------------------------------------------------------
# 6. Train the model
# ------------------------------------------------------------
model.fit(
    X_train, y_train,
    epochs=120,
    batch_size=8,
    validation_data=(X_test, y_test),
    verbose=1
)

# ------------------------------------------------------------
# 7. Evaluate and print accuracy
# ------------------------------------------------------------
loss, accuracy = model.evaluate(X_test, y_test, verbose=0)
print(f"\n✅ Test Accuracy: {accuracy * 100:.2f}%")

# ------------------------------------------------------------
# 8. Save the model and convert to .tflite
# ------------------------------------------------------------
model.save("oil_quality_model.h5")

converter = tf.lite.TFLiteConverter.from_keras_model(model)
tflite_model = converter.convert()

with open("oil_quality_model.tflite", "wb") as f:
    f.write(tflite_model)

print("✅ oil_quality_model.tflite generated successfully!")

